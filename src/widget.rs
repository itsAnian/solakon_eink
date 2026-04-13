use epd_waveshare::{color::Color, epd2in13_v2::Display2in13};
use log::*;

use embedded_graphics::{
    mono_font::{ascii::FONT_7X13, ascii::FONT_9X15_BOLD, MonoFont, MonoTextStyle},
    prelude::{Point, Primitive, Size},
    primitives::{PrimitiveStyle, Rectangle},
    text::Text,
    Drawable,
};

pub struct Widget {
    pub value: f64,
    pub unit: String,
    pub font_value_unit: MonoFont<'static>,
    pub offset_value_unit: Point,
    pub text: String,
    pub font_text: MonoFont<'static>,
    pub offset_text: Point,
    pub color: Color,
    pub size: Option<Size>,
    pub point: Option<Point>,
}

impl Widget {
    pub fn new(
        value: f64,
        unit: String,
        font_value_unit: MonoFont<'static>,
        offset_value_unit: Point,
        text: String,
        font_text: MonoFont<'static>,
        offset_text: Point,
        color: Color,
        size: Option<Size>,
        point: Option<Point>,
    ) -> Self {
        Self {
            value,
            unit,
            font_value_unit,
            offset_value_unit,
            text,
            font_text,
            offset_text,
            color,
            size,
            point,
        }
    }

    pub fn set_point(&mut self, point: Point) {
        self.point = Some(point);
    }

    pub fn set_size(&mut self, size: Size) {
        self.size = Some(size);
    }

    pub fn set_value(&mut self, value: f64) {
        self.value = value;
    }

    pub fn draw_widget(&self, display: &mut Display2in13) {
        let _ = Self::draw_border(self, display);
        let _ = Self::draw_value_unit(self, display);
        let _ = Self::draw_text(self, display);
    }

    fn draw_border(&self, display: &mut Display2in13) {
        let point = self.point.expect("Error: Point did not get set!");
        let size = self.size.expect("Error: Size did not get set!");

        if self.color == Color::Black {
            let _ = Rectangle::new(point, size)
                .into_styled(PrimitiveStyle::with_fill(Color::White))
                .draw(display);
        } else {
            let _ = Rectangle::new(point, size)
                .into_styled(PrimitiveStyle::with_fill(Color::Black))
                .draw(display);
        }

        let _ = Rectangle::new(point, size)
            .into_styled(PrimitiveStyle::with_stroke(self.color, 2))
            .draw(display);
    }

    fn draw_value_unit(&self, display: &mut Display2in13) {
        let point = self.point.expect("Error: Point did not get set!");

        let style = MonoTextStyle::new(&self.font_value_unit, self.color);
        let text = format!("{} {}", self.value, self.unit);
        //TODO: make the offset variable
        let _ = Text::new(&text, point - self.offset_value_unit, style).draw(display);
    }

    fn draw_text(&self, display: &mut Display2in13) {
        let point = self.point.expect("Error: Point did not get set!");

        let style = MonoTextStyle::new(&self.font_text, self.color);
        //TODO: make the offset variable
        let _ = Text::new(&self.text, point - self.offset_text, style).draw(display);
    }
}
