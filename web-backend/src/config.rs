use std::env;
use std::str::FromStr;
use std::sync::OnceLock;

#[derive(Debug, Clone)]
pub struct Config {
    /// Strength of image blurring. Must be odd. Values above 9 start to drop important details.
    pub blur_strength: i32,
    /// Douglas-Peucker smoothing tolerance in pixels. 1.0 removes staircase noise, raise for fewer points.
    pub smoothing_epsilon_px: f64,
    /// Minimum arc perimeter in pixels. Smaller arcs are discarded.
    pub min_arc_perimeter: f64,
}

impl Config {
    #[must_use]
    pub fn from_env() -> Self {
        let mut blur_strength = Self::env_or("BLUR_STRENGTH", 9);

        // OpenCV-style blur kernels must be odd and positive
        if blur_strength < 1 {
            eprintln!("BLUR_STRENGTH must be positive, using 1");
            blur_strength = 1;
        } else if blur_strength % 2 == 0 {
            eprintln!("BLUR_STRENGTH must be odd, using {}", blur_strength + 1);
            blur_strength += 1;
        }

        Self {
            blur_strength,
            smoothing_epsilon_px: Self::env_or("SMOOTHING_EPSILON_PX", 1.0),
            min_arc_perimeter: Self::env_or("MIN_ARC_PERIMETER", 15.0),
        }
    }

    fn env_or<T: FromStr>(key: &str, default: T) -> T {
        match env::var(key) {
            Ok(v) => v.trim().parse().unwrap_or_else(|_| {
                eprintln!("Invalid value for {key}: {v:?}, using default");
                default
            }),
            Err(_) => default,
        }
    }
}

static CONFIG: OnceLock<Config> = OnceLock::new();

pub fn config() -> &'static Config {
    CONFIG.get_or_init(Config::from_env)
}
