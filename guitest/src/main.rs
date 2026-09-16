use raylib::{prelude::*};

fn main() {
    let (mut rl, thread) = raylib::init()
        .size(640, 480)
        .title("Testing")
        .resizable()
        .build();

    let mut cam = Camera3D::perspective(
        Vector3::new(0.0, 10.0, 10.0),
        Vector3::ZERO,
        Vector3::Y,
        45.0,
    );

    let cube_position = Vector3::new(0., 0., 0.);

    rl.disable_cursor();

    rl.set_target_fps(60);
    
    while !rl.window_should_close() {
        cam.update_camera(CameraMode::CAMERA_FREE);

        if rl.is_key_down(KeyboardKey::KEY_Z) {
            cam.target = Vector3::ZERO
        }

        rl.draw(&thread, |mut d| {
            d.clear_background(Color::RAYWHITE);

            d.draw_mode3D(&mut cam, |mut d| {
                d.draw_cube(cube_position, 2., 2., 2., Color::RED);
                d.draw_cube_wires(cube_position, 2., 2., 2., Color::MAROON);

                d.draw_grid(10, 1.);
            });
        });
    }
}
