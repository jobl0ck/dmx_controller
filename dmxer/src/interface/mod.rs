use dmx512_rdm_protocol::dmx::DmxUniverse;
use dmx512_rdm_protocol::rdm::request::RdmRequest;
use dmx512_rdm_protocol::rdm::response::RdmResponse;
use serialport;
use std::fmt::Display;
use std::time::Duration;

use std::error::Error;

#[derive(Clone, Debug, PartialEq)]
pub struct InterfaceError {
    pub description: String,
}

impl Error for InterfaceError {
    fn description(&self) -> &str {
        return &self.description;
    }
}

impl Display for InterfaceError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Interface error: {}", self.description)
    }
}

pub struct UsbInterface {
    port : Box<dyn serialport::SerialPort>,
    pub universe : [DmxUniverse; 4],
}

pub enum IOMode {
    Idle,
    Output,
    AutoInput,
    ManualInput
}

impl IOMode {
    pub fn to_int(&self) -> u8 {
        match self {
            Self::Idle => 0x00,
            Self::Output => 0x01,
            Self::AutoInput => 0x02,
            Self::ManualInput => 0x03,
        }
    }
}

impl UsbInterface {
    pub fn new(name: &str) -> Result<Self, Box<dyn Error>> {
        let port = serialport::new(name, 115200)
            .timeout(Duration::from_millis(1000))
            .open()?;

        Ok(Self {
            port: port,
            universe: [
                DmxUniverse::new(512)?,
                DmxUniverse::new(512)?,
                DmxUniverse::new(512)?,
                DmxUniverse::new(512)?,
            ]
        })
    }

    fn send_and_handle_response(&mut self, buf: &[u8]) -> Result<(), Box<dyn Error>> {
        self.port.write(buf)?;
        let mut resp = [0xff; 1];
        self.port.read(&mut resp)?;

        if resp[0] == 0 {
            Ok(())
        } else {
            Err(Box::new(InterfaceError{description: format!("Error response code {}", resp[0])}))
        }
    }

    pub fn set_port_mode(&mut self, port_id: usize, mode: IOMode) -> Result<(), Box<dyn Error>> {
        self.send_and_handle_response(&[0xff, port_id as u8, mode.to_int()])
    }

    fn write_universe_buf(&mut self, port_id: usize, buf: &[u8]) -> Result<(), Box<dyn Error>> {
        if buf.len() != 513 {
            return Err(Box::new(InterfaceError{description: "universe buffer not 513 bytes long".to_owned()}));
        }

        let buf = [&[0x01, port_id as u8], buf].concat();

        self.send_and_handle_response(&buf)?;

        Ok(())
    }

    pub fn write_universe(&mut self, port_id: usize) -> Result<(), Box<dyn Error>> {
        self.write_universe_buf(port_id, self.universe[port_id].encode().as_slice())
    }

    fn read_universe_buf(&mut self, port_id: usize, buf: &mut [u8; 513]) -> Result<(), Box<dyn Error>> {
        self.send_and_handle_response(&[0x02, port_id as u8])?;

        self.port.read_exact(buf)?;

        Ok(())
    }

    pub fn read_universe(&mut self, port_id: usize) -> Result<(), Box<dyn Error>> {
        let mut buf = [0; 513];

        self.read_universe_buf(port_id, &mut buf)?;

        self.universe[port_id] = DmxUniverse::decode(&buf)?;

        Ok(())
    }

    pub fn blocking_wait_for_output(&mut self, port_id: usize) -> Result<(), Box<dyn Error>> {
        self.send_and_handle_response(&[0x03, port_id as u8])?;

        Ok(())
    }

    pub fn do_rdm_without_response(&mut self, port_id: usize, request: RdmRequest)-> Result<(), Box<dyn Error>> {
        let mut buf = [0; 513];
        let encoded = request.encode();

        buf[0..encoded.len()].copy_from_slice(encoded.as_slice());

        self.write_universe_buf(port_id, &buf)?;
        self.blocking_wait_for_output(port_id)?; // this is very important lol

        Ok(())
    }

    pub fn do_rdm_with_response(&mut self, port_id: usize, request: RdmRequest) -> Result<RdmResponse, Box<dyn Error>> {
        self.do_rdm_without_response(port_id, request)?;

        self.set_port_mode(port_id, IOMode::ManualInput)?;

        let mut buf= [0; 513];
        
        self.read_universe_buf(port_id, &mut buf)?;

        println!("{buf:#?}");

        let response = RdmResponse::decode(&buf)?;

        Ok(response)
    }
}