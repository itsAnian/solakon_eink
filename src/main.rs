mod widget;
use crate::widget::Widget;
use dotenvy_macro::dotenv;
use embedded_graphics::{
    prelude::{Point, Primitive, Size},
    primitives::{PrimitiveStyle, Rectangle},
    Drawable,
};
use epd_waveshare::{
    color::Color,
    epd2in13_v2::{Display2in13, Epd2in13},
    prelude::{DisplayRotation, WaveshareDisplay},
};
use esp_idf_svc::hal::{
    delay::{Ets, FreeRtos},
    gpio::{AnyIOPin, Input, Output, PinDriver, Pull},
    peripherals::Peripherals,
    spi::{
        config::{Config, DriverConfig},
        SpiDeviceDriver, SpiDriver, SPI2,
    },
};
mod wifi;
use crate::wifi::wifi_setup;
use std::net::SocketAddr;
use std::time::Duration;
use tokio_modbus::client::tcp::connect;
use tokio_modbus::prelude::*;

pub struct EInkDisplay {
    pub spi: SPI2<'static>,
    pub busy: PinDriver<'static, Input>,
    pub dc: PinDriver<'static, Output>,
    pub rst: PinDriver<'static, Output>,
    pub sclk: AnyIOPin<'static>,
    pub sdo: AnyIOPin<'static>,
    pub cs: Option<AnyIOPin<'static>>,
    pub sdi: Option<AnyIOPin<'static>>,
}

async fn read_modbus_data() {
    let modbus_address = dotenv!("MODBUS_SERVER");
    let socket_addr: SocketAddr = modbus_address.parse().unwrap();
    println!("Verbinde mit Modbus Server unter {}...", socket_addr);

    // 3. Asynchroner Verbindungsaufbau (.await blockiert nicht den Thread, sondern pausiert nur die Task)
    match connect(socket_addr).await {
        Ok(mut ctx) => {
            println!("Erfolgreich verbunden!");

            // 4. Asynchrones Auslesen der Register
            let starting_address = 0x00;
            let quantity = 5;

            match ctx.read_holding_registers(starting_address, quantity).await {
                Ok(data) => {
                    println!("Erfolgreich gelesene Daten: {:?}", data);
                    // Hier kannst du die Daten für dein E-Ink aufbereiten
                }
                Err(e) => println!("Fehler beim Lesen: {:?}", e),
            }

            // 5. Asynchrones Trennen
            let _ = ctx.disconnect().await;
        }
        Err(e) => println!("Verbindungsfehler: {:?}", e),
    }
}

fn main() -> anyhow::Result<()> {
    //define
    esp_idf_svc::log::EspLogger::initialize_default();
    esp_idf_svc::sys::link_patches();

    let peripherals = Peripherals::take()?;

    let modem = peripherals.modem;
    let spi2 = peripherals.spi2;
    let pins = peripherals.pins;

    // let _wifi = wifi::wifi_setup(modem)?;

    let eink_display = EInkDisplay {
        spi: spi2,
        busy: PinDriver::input(pins.gpio4, Pull::Down).unwrap(),
        dc: PinDriver::output(pins.gpio17).unwrap(),
        rst: PinDriver::output(pins.gpio16).unwrap(),
        sclk: pins.gpio18.into(),
        sdo: pins.gpio23.into(),
        cs: Some(pins.gpio5.into()),
        sdi: None,
    };

    let spi_config = DriverConfig::new();
    let spi_driver = SpiDriver::new(
        eink_display.spi,
        eink_display.sclk,
        eink_display.sdo,
        eink_display.sdi,
        &spi_config,
    )
    .unwrap();
    let spi_driver_config = Config::default();
    let mut spi_device =
        SpiDeviceDriver::new(spi_driver, eink_display.cs, &spi_driver_config).unwrap();

    let mut ets = Ets;
    let mut epd = Epd2in13::new(
        &mut spi_device,
        eink_display.busy,
        eink_display.dc,
        eink_display.rst,
        &mut ets,
        None,
    )
    .unwrap();

    let mut display = Display2in13::default();
    display.set_rotation(DisplayRotation::Rotate90);
    epd.clear_frame(&mut spi_device, &mut ets).unwrap();

    let mut widgets: [[Widget; 4]; 2] = [
        [
            Widget::new(
                1.0,
                String::from("kWh"),
                String::from("Generiert"),
                Color::Black,
                None,
                None,
            ),
            Widget::new(
                1.1,
                String::from("kWh"),
                String::from("Verbrauch"),
                Color::Black,
                None,
                None,
            ),
            Widget::new(
                1.2,
                String::from("kWh"),
                String::from("aus Akku"),
                Color::Black,
                None,
                None,
            ),
            Widget::new(
                1.3,
                String::from("%"),
                String::from("Speicher"),
                Color::Black,
                None,
                None,
            ),
        ],
        [
            Widget::new(
                2.0,
                String::from("Watt"),
                String::from("Solar"),
                Color::Black,
                None,
                None,
            ),
            Widget::new(
                2.1,
                String::from("Watt"),
                String::from("Verbrauch"),
                Color::Black,
                None,
                None,
            ),
            Widget::new(
                2.2,
                String::from("Watt"),
                String::from("aus Akku"),
                Color::Black,
                None,
                None,
            ),
            Widget::new(
                2.3,
                String::from("kWh"),
                String::from("Abgegeben"),
                Color::Black,
                None,
                None,
            ),
        ],
    ];

    let cell_width = 250 / 4;
    let cell_height = 122 / 2;

    for i in 0..widgets.len() {
        for ii in 0..widgets[i].len() {
            widgets[i][ii].set_point(Point::new(cell_width * ii as i32, cell_height * i as i32));
            widgets[i][ii].set_size(Size::new(cell_width as u32, cell_height as u32));
            widgets[i][ii].draw_widget(&mut display);
        }
    }

    //load into display ram
    epd.update_frame(&mut spi_device, display.buffer(), &mut ets)
        .unwrap();

    //write to display
    epd.display_frame(&mut spi_device, &mut ets).unwrap();

    //display sleep
    epd.sleep(&mut spi_device, &mut ets).unwrap();

    //display wake up
    // epd.wake_up(&mut spi_device, &mut ets).unwrap();
    loop {
        FreeRtos::delay_ms(1000);
    }

    Ok(())
}
