use std::env;
use std::fs;
use std::path::PathBuf;

const SAMPLES: u32 = 4;
const VIEWBOX: f64 = 64.0;
const CORNER_RADIUS: f64 = 14.0;

fn cross(a: (f64, f64), b: (f64, f64), p: (f64, f64)) -> f64 {
    (b.0 - a.0) * (p.1 - a.1) - (b.1 - a.1) * (p.0 - a.0)
}

fn inside_polygon(point: (f64, f64), vertices: &[(f64, f64)]) -> bool {
    let mut positive = false;
    let mut negative = false;

    for index in 0..vertices.len() {
        let side = cross(vertices[index], vertices[(index + 1) % vertices.len()], point);
        positive |= side > 1e-9;
        negative |= side < -1e-9;
        if positive && negative {
            return false;
        }
    }

    true
}

// This is a small, dependency-free rasterizer for design/app-icon.svg. The geometry check
// below deliberately fails if the canonical Nested mark changes without updating this renderer.
fn is_white_at(x: f64, y: f64) -> bool {
    let nearest_x = x.clamp(CORNER_RADIUS, VIEWBOX - CORNER_RADIUS);
    let nearest_y = y.clamp(CORNER_RADIUS, VIEWBOX - CORNER_RADIUS);
    let inside_rounded_square = (x - nearest_x).powi(2) + (y - nearest_y).powi(2)
        <= CORNER_RADIUS.powi(2);
    if !inside_rounded_square {
        return false;
    }

    let in_keyhole_circle = (x - 32.0).powi(2) + (y - 26.0).powi(2) <= 11.0_f64.powi(2);
    let in_keyhole_stem = inside_polygon(
        (x, y),
        &[(27.0, 31.0), (37.0, 31.0), (40.0, 48.0), (24.0, 48.0)],
    );
    let in_play_triangle = inside_polygon(
        (x, y),
        &[(27.0, 19.0), (27.0, 33.0), (40.0, 26.0)],
    );

    in_play_triangle || !(in_keyhole_circle || in_keyhole_stem)
}

fn alpha_mask(size: u32) -> Vec<u8> {
    let mut alpha = vec![0; (size * size) as usize];
    let sample_count = (SAMPLES * SAMPLES) as u32;

    for y in 0..size {
        for x in 0..size {
            let mut covered = 0_u32;
            for sy in 0..SAMPLES {
                for sx in 0..SAMPLES {
                    let view_x = (x as f64 + (sx as f64 + 0.5) / SAMPLES as f64)
                        * VIEWBOX / size as f64;
                    let view_y = (y as f64 + (sy as f64 + 0.5) / SAMPLES as f64)
                        * VIEWBOX / size as f64;
                    if is_white_at(view_x, view_y) {
                        covered += 1;
                    }
                }
            }
            alpha[(y * size + x) as usize] =
                ((covered * 255 + sample_count / 2) / sample_count) as u8;
        }
    }

    alpha
}

fn push_u16(bytes: &mut Vec<u8>, value: u16) {
    bytes.extend_from_slice(&value.to_le_bytes());
}

fn push_u32(bytes: &mut Vec<u8>, value: u32) {
    bytes.extend_from_slice(&value.to_le_bytes());
}

fn push_i32(bytes: &mut Vec<u8>, value: i32) {
    bytes.extend_from_slice(&value.to_le_bytes());
}

fn dib_image(size: u32, alpha: &[u8]) -> Vec<u8> {
    let xor_bytes = size * size * 4;
    let mask_stride = ((size + 31) / 32) * 4;
    let mask_bytes = mask_stride * size;
    let image_bytes = xor_bytes + mask_bytes;
    let mut image = Vec::with_capacity((40 + image_bytes) as usize);

    // BITMAPINFOHEADER: ICO DIB height contains both the colour bitmap and AND mask.
    push_u32(&mut image, 40);
    push_i32(&mut image, size as i32);
    push_i32(&mut image, (size * 2) as i32);
    push_u16(&mut image, 1);
    push_u16(&mut image, 32);
    push_u32(&mut image, 0); // BI_RGB
    push_u32(&mut image, image_bytes);
    push_i32(&mut image, 0);
    push_i32(&mut image, 0);
    push_u32(&mut image, 0);
    push_u32(&mut image, 0);

    // XOR bitmap is bottom-up BGRA. Alpha carries smooth transparency.
    for y in (0..size).rev() {
        for x in 0..size {
            let a = alpha[(y * size + x) as usize];
            image.extend_from_slice(&[255, 255, 255, a]);
        }
    }

    // AND mask is also bottom-up. Set a bit for transparent pixels for older icon readers.
    let mask_start = image.len();
    image.resize(mask_start + mask_bytes as usize, 0);
    for y in 0..size {
        for x in 0..size {
            if alpha[(y * size + x) as usize] < 128 {
                let row = ((size - 1 - y) * mask_stride) as usize;
                let byte_index = mask_start + row + (x / 8) as usize;
                image[byte_index] |= 0x80 >> (x % 8);
            }
        }
    }

    image
}

fn build_ico() -> Vec<u8> {
    let sizes = [16_u32, 24, 32, 48, 64, 128];
    let images: Vec<Vec<u8>> = sizes
        .iter()
        .map(|size| dib_image(*size, &alpha_mask(*size)))
        .collect();

    let mut ico = Vec::new();
    push_u16(&mut ico, 0);
    push_u16(&mut ico, 1);
    push_u16(&mut ico, sizes.len() as u16);

    let mut offset = 6_u32 + (16 * sizes.len() as u32);
    for (size, image) in sizes.iter().zip(&images) {
        ico.push(*size as u8);
        ico.push(*size as u8);
        ico.push(0); // palette count
        ico.push(0);
        push_u16(&mut ico, 1);
        push_u16(&mut ico, 32);
        push_u32(&mut ico, image.len() as u32);
        push_u32(&mut ico, offset);
        offset += image.len() as u32;
    }

    for image in images {
        ico.extend_from_slice(&image);
    }
    ico
}

fn main() {
    println!("cargo:rerun-if-changed=build.rs");
    println!("cargo:rerun-if-changed=../../design/app-icon.svg");

    let target_os = env::var("CARGO_CFG_TARGET_OS").unwrap_or_default();
    if target_os != "windows" {
        return;
    }

    const REQUIRED_SVG_FRAGMENTS: &[&str] = &[
        "viewBox=\"0 0 64 64\"",
        "rx=\"14\"",
        "<circle cx=\"32\" cy=\"26\" r=\"11\"",
        "<path d=\"M27 31 H37 L40 48 H24 Z\"",
        "<path d=\"M27 19 L27 33 L40 26 Z\"",
    ];
    let canonical_svg = include_str!("../../design/app-icon.svg");
    for fragment in REQUIRED_SVG_FRAGMENTS {
        assert!(
            canonical_svg.contains(fragment),
            "design/app-icon.svg changed; update the Windows icon renderer in launcher/native/build.rs"
        );
    }

    let out_dir = PathBuf::from(env::var_os("OUT_DIR").expect("Cargo did not set OUT_DIR"));
    let icon_path = out_dir.join("sapie.ico");
    fs::write(&icon_path, build_ico()).expect("failed to write SAPIE Windows icon");

    // Forward slashes are accepted by the Windows resource compiler and avoid escaping paths.
    let icon_path = icon_path.to_string_lossy().replace('\\', "/");
    let resource_path = out_dir.join("sapie.rc");
    fs::write(&resource_path, format!("1 ICON \"{icon_path}\"\n"))
        .expect("failed to write SAPIE Windows resource script");

    embed_resource::compile(&resource_path, embed_resource::NONE)
        .manifest_optional()
        .expect("failed to embed SAPIE's Windows application icon");
}
