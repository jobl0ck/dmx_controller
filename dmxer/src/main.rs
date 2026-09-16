use std::{error::Error, thread::sleep, time::Duration};

use dmx512_rdm_protocol::rdm::{self, DeviceUID, request::RdmRequest};
use serialport::{self, SerialPortType};

pub mod interface;

use crate::interface::UsbInterface;

fn find_usbdmx_deviceinfo() -> Result<Vec<String>, Box<dyn Error>> {
    let ports = serialport::available_ports()?;

    Ok(ports.iter().filter(|e| {
        match &e.port_type {
            SerialPortType::UsbPort(data) => data.vid == 0x2e8a && data.pid == 0x000a,
            _ => false,
        }
    }).map(|e| {
        e.port_name.clone()
    }).collect())
}

fn main() {
    let devices = find_usbdmx_deviceinfo().unwrap();
    
    match devices.len() {
        ..1 => panic!("could not find any usbdmx devices"),
        1 => (),
        1.. => panic!("found multiple devices, this is not supported")
    }

    println!("Found a usbdmx device at {}", devices[0]);

    let mut iface = UsbInterface::new(&devices[0]).expect("error");

    iface.set_port_mode(0, interface::IOMode::Output).expect("output mode setting");
    
    //iface.universe[0].set_all_channel_values(0xff);

    //loop {
    //    iface.write_universe(0).expect("write error");
    //    sleep(Duration::from_millis(1000/40));
    //}

    let resp = iface.do_rdm_without_response(0, RdmRequest {
        destination_uid: rdm::DeviceUID::broadcast_to_all_devices(),
        source_uid: rdm::DeviceUID { manufacturer_id: 0x1337, device_id: 0x13371337 },
        transaction_number: 0,
        port_id: 0x01,
        sub_device_id: rdm::SubDeviceId::RootDevice,
        parameter: rdm::request::RequestParameter::DiscUnMute
    }).expect("rdm error 1");

    let resp = iface.do_rdm_with_response(0, RdmRequest {
        destination_uid: rdm::DeviceUID::broadcast_to_all_devices(),
        source_uid: rdm::DeviceUID { manufacturer_id: 0x1337, device_id: 0x13371337 },
        transaction_number: 1,
        port_id: 0x01,
        sub_device_id: rdm::SubDeviceId::RootDevice,
        parameter: rdm::request::RequestParameter::DiscUniqueBranch { 
            lower_bound_uid: DeviceUID::new(0, 0),
            upper_bound_uid: DeviceUID::new(0xffff, 0xffffffff) }
    }).expect("rdm error 2");

    println!("{resp:#?}");
}
