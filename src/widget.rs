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
    pub text: String,
    pub font_text: MonoFont<'static>,
    pub color: Color,
    pub size: Option<Size>,
    pub point: Option<Point>,
}

impl Widget {
    pub fn new(
        value: f64,
        unit: String,
        font_value_unit: MonoFont<'static>,
        text: String,
        font_text: MonoFont<'static>,
        color: Color,
        size: Option<Size>,
        point: Option<Point>,
    ) -> Self {
        Self {
            value,
            unit,
            font_value_unit,
            text,
            font_text,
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
        let _ = Text::new(&text, point - Point::new(-10, -15), style).draw(display);
    }

    fn draw_text(&self, display: &mut Display2in13) {
        let point = self.point.expect("Error: Point did not get set!");

        let style = MonoTextStyle::new(&self.font_text, self.color);
        let _ = Text::new(&self.text, point - Point::new(-10, -30), style).draw(display);
    }
}
