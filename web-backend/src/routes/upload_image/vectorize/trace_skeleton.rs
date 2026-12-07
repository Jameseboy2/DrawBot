use opencv::Result;
use opencv::core::Point;
use opencv::imgproc::{CC_STAT_AREA, connected_components_with_stats};
use opencv::prelude::*;

#[allow(clippy::missing_errors_doc, clippy::filter_map_bool_then)]
pub fn trace_skeleton(thinned: &Mat) -> Result<Vec<Vec<Point>>> {
    let skeleton = Skeleton::from_mat(thinned)?;
    let mut tracer = Tracer::new(&skeleton);

    // Endpoints go first so open strokes are traced end to end rather than from the middle.
    // Whatever is left afterwards is a closed loop, so any pixel is a fine starting point.
    let endpoints: Vec<Point> = skeleton
        .all_set_pixels()
        .filter(|&p| skeleton.is_endpoint(p))
        .collect();

    let strokes = endpoints
        .into_iter()
        .chain(skeleton.all_set_pixels())
        .filter_map(|start| (!tracer.point_is_visited(start)).then(|| tracer.trace_from(start)))
        .collect();

    Ok(strokes)
}

/// A read-only view of a thinned (1px wide) binary image.
struct Skeleton {
    width: i32,
    height: i32,
    pixels: Vec<bool>,
}

#[allow(clippy::cast_sign_loss, clippy::cast_possible_truncation)]
impl Skeleton {
    fn from_mat(mat: &Mat) -> Result<Self> {
        let config = crate::config::config();

        let mut labels = Mat::default();
        let mut stats = Mat::default();
        let mut centroids = Mat::default();
        let label_count = connected_components_with_stats(
            mat,
            &mut labels,
            &mut stats,
            &mut centroids,
            8,
            opencv::core::CV_32S,
        )?;

        // Label 0 is the background.
        let keep: Vec<bool> = (0..label_count)
            .map(|label| {
                let area = *stats.at_2d::<i32>(label, CC_STAT_AREA)?;
                Ok(label != 0 && area >= config.min_arc_perimeter as i32)
            })
            .collect::<Result<_>>()?;

        Ok(Self {
            width: mat.cols(),
            height: mat.rows(),
            pixels: labels
                .data_typed::<i32>()?
                .iter()
                .map(|&label| keep[label as usize])
                .collect(),
        })
    }

    fn index(&self, point: Point) -> Option<usize> {
        if point.x >= 0 && point.y >= 0 && point.x < self.width && point.y < self.height {
            Some((point.y * self.width + point.x) as usize)
        } else {
            None
        }
    }

    fn point_is_set(&self, point: Point) -> bool {
        self.index(point).is_some_and(|i| self.pixels[i])
    }

    /// Every set pixel, in row-major order.
    fn all_set_pixels(&self) -> impl Iterator<Item = Point> + '_ {
        (0..self.height)
            .flat_map(move |y| (0..self.width).map(move |x| Point::new(x, y)))
            .filter(|&point| self.point_is_set(point))
    }

    /// Get set pixels among the 8 surrounding `p`.
    fn neighbors(&self, point: Point) -> impl Iterator<Item = Point> + '_ {
        WALK_STEPS
            .iter()
            .map(move |&(dx, dy)| Point::new(point.x + dx, point.y + dy))
            .filter(|&neighbor| self.point_is_set(neighbor))
    }

    fn is_endpoint(&self, p: Point) -> bool {
        let ring: Vec<bool> = NEIGHBOR_RING
            .iter()
            .map(|&(dx, dy)| self.point_is_set(Point::new(p.x + dx, p.y + dy)))
            .collect();
        let runs = (0..8).filter(|&i| !ring[i] && ring[(i + 1) % 8]).count();
        runs == 1
    }
}

struct Tracer<'a> {
    skeleton: &'a Skeleton,
    /// 0 = untouched, otherwise the id of the stroke that claimed the pixel.
    stroke_ids: Vec<u32>,
    next_id: u32,
}

impl<'a> Tracer<'a> {
    fn new(skeleton: &'a Skeleton) -> Self {
        Self {
            skeleton,
            stroke_ids: vec![0; skeleton.pixels.len()],
            next_id: 1,
        }
    }

    fn stroke_id_at(&self, point: Point) -> u32 {
        self.skeleton.index(point).map_or(0, |i| self.stroke_ids[i])
    }

    fn point_is_visited(&self, point: Point) -> bool {
        self.stroke_id_at(point) != 0
    }

    fn claim_point(&mut self, point: Point, stroke_id: u32) {
        if let Some(i) = self.skeleton.index(point) {
            self.stroke_ids[i] = stroke_id;
        }
    }

    fn next_step_from_point(&self, from: Point) -> Option<Point> {
        self.skeleton
            .neighbors(from)
            .find(|&neighbor| !self.point_is_visited(neighbor))
    }

    /// Follows unvisited pixels from `from` (exclusive) until the stroke runs out.
    /// Then stitches onto an adjacent pixel of another stroke, if any, so junctions have no gaps.
    fn walk(&mut self, from: Point, stroke_id: u32) -> Vec<Point> {
        let mut path = Vec::new();
        let mut current = from;

        while let Some(next) = self.next_step_from_point(current) {
            self.claim_point(next, stroke_id);
            path.push(next);
            current = next;
        }

        let join = self.skeleton.neighbors(current).find(|&neighbor| {
            self.stroke_id_at(neighbor) != 0 && self.stroke_id_at(neighbor) != stroke_id
        });
        path.extend(join);
        path
    }

    fn trace_from(&mut self, start: Point) -> Vec<Point> {
        let id = self.next_id;
        self.next_id += 1;
        self.claim_point(start, id);

        let forward = self.walk(start, id);
        let mut path = self.walk(start, id); // the other direction, if there is one
        path.reverse();
        path.push(start);
        path.extend(forward);

        // The walk can't revisit pixels, so a loop ends one pixel short of its start.
        if path.len() > 3 && are_adjacent(path[0], path[path.len() - 1]) {
            path.push(path[0]);
        }
        path
    }
}

fn are_adjacent(a: Point, b: Point) -> bool {
    (a.x - b.x).abs().max((a.y - b.y).abs()) == 1
}

/// Neighbors in clockwise order, so adjacent entries are adjacent pixels.
const NEIGHBOR_RING: [(i32, i32); 8] = [
    (-1, -1),
    (0, -1),
    (1, -1),
    (1, 0),
    (1, 1),
    (0, 1),
    (-1, 1),
    (-1, 0),
];

const WALK_STEPS: [(i32, i32); 8] = [
    (1, 0),
    (-1, 0),
    (0, 1),
    (0, -1),
    (1, 1),
    (-1, 1),
    (1, -1),
    (-1, -1),
];
