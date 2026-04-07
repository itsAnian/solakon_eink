use embedded_graphics::{
    mono_font::{ascii::FONT_6X10, iso_8859_1::FONT_6X13, MonoTextStyle},
    prelude::{Point, Primitive, Size},
    primitives::{PrimitiveStyle, Rectangle},
    text::Text,
    Drawable,
};
use epd_waveshare::{
    color::Color,
    epd2in13_v2::{Display2in13, Epd2in13},
    prelude::{DisplayRotation, WaveshareDisplay},
};
use esp_idf_svc::hal::{
    delay::{Delay, Ets, FreeRtos},
    gpio::{AnyIOPin, AnyInputPin, Input, Output, PinDriver, Pull},
    peripherals::Peripherals,
    spi::{
        config::{Config, DriverConfig},
        SpiDeviceDriver, SpiDriver, SPI2,
    },
};
use esp_idf_svc::log::EspLogger;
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

fn define_pins() -> EInkDisplay {
    let peripherals = Peripherals::take().unwrap();
    EInkDisplay {
        spi: peripherals.spi2,

        busy: PinDriver::input(peripherals.pins.gpio4, Pull::Down).unwrap(),
        dc: PinDriver::output(peripherals.pins.gpio17).unwrap(),
        rst: PinDriver::output(peripherals.pins.gpio16).unwrap(),

        sclk: peripherals.pins.gpio18.into(),    // VSPI CLK
        sdo: peripherals.pins.gpio23.into(),     // VSPI MOSI
        cs: Some(peripherals.pins.gpio5.into()), // VSPI CS
        sdi: None,
    }
}

async fn read_modbus_data() {
    let socket_addr: SocketAddr = "".parse().unwrap();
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

    let peripherals_wifi = Peripherals::take()?;
    let _wifi = wifi::wifi_setup(peripherals_wifi.modem)?;

    let eink_display = define_pins();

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
    display.set_rotation(DisplayRotation::Rotate270);
    epd.clear_frame(&mut spi_device, &mut ets).unwrap();

    //draw white
    let _ = Rectangle::new(Point::new(0, 0), Size::new(250, 130))
        .into_styled(PrimitiveStyle::with_fill(Color::White))
        .draw(&mut display);

    //draw text
    let style = MonoTextStyle::new(&FONT_6X13, Color::Black);
    let _ = Text::new("Hello World", Point::new(0, 50), style).draw(&mut display);

    //load into display ram
    epd.update_frame(&mut spi_device, display.buffer(), &mut ets)
        .unwrap();

    //write to display
    epd.display_frame(&mut spi_device, &mut ets).unwrap();

    //display sleep
    epd.sleep(&mut spi_device, &mut ets).unwrap();

    //display wake up
    // epd.wake_up(&mut spi_device, &mut ets).unwrap();
    read_modbus_data();
    loop {
        FreeRtos::delay_ms(1000);
    }

    Ok(())
}
