# Scene file format

A scene is a JSON file with three parts: the **camera**, named **materials**, and a list of
**objects**. File names inside a scene (meshes, image textures) are relative to the scene file's own
folder. Colours are `[red, green, blue]` in linear light, normally 0–1 (lights go higher); points and
vectors are `[x, y, z]`, with y pointing up.

```json
{
    "camera":    { ... },
    "materials": { "name": { ... }, ... },
    "objects":   [ { ... }, ... ]
}
```

A small complete example is [`scenes/three-spheres.json`](../scenes/three-spheres.json); the
[Cornell box](../scenes/cornell-box.json) shows quads, boxes and a light.

## Camera

Every key is optional.

| Key | Meaning | Default |
|---|---|---|
| `width` | image width in pixels | 100 |
| `aspect_ratio` | width ÷ height | 1.0 |
| `samples_per_pixel` | rays averaged per pixel: quality vs. time | 10 |
| `max_depth` | maximum bounces per ray | 10 |
| `vfov` | vertical field of view, degrees | 90 |
| `lookfrom` | camera position | `[0, 0, 0]` |
| `lookat` | point the camera looks at | `[0, 0, -1]` |
| `vup` | which way is up for the camera | `[0, 1, 0]` |
| `defocus_angle` | lens blur: 0 is perfectly sharp; larger is blurrier | 0 |
| `focus_dist` | distance to the plane that's in focus | 10 |
| `background` | colour of rays that hit nothing; without it, a sky gradient | sky |

`--width` and `--spp` on the command line override `width` and `samples_per_pixel`.

## Materials

An object of named materials. Objects refer to them by name, and several objects can share one.

| `type` | Keys | Looks like |
|---|---|---|
| `lambertian` | `color`, or `texture` | matte: paper, clay, chalk |
| `metal` | `color`, `fuzz` (0 = mirror … 1 = rough; default 0) | polished or brushed metal |
| `dielectric` | `refraction_index` (glass 1.5, water 1.33, diamond 2.4) | glass, water |
| `light` | `color`, or `texture` | a glowing surface |

### Textures

Used as `"texture": { ... }` in a `lambertian` or `light` material, instead of `color`.

| `type` | Keys | |
|---|---|---|
| `checker` | `scale` (cube size), `even`, `odd` (colours) | a 3D checkerboard |
| `image` | `file` (a PPM image, P3 or P6, 8-bit) | an image wrapped on using texture coordinates |

Convert other image formats with ImageMagick: `magick photo.jpg -depth 8 photo.ppm`.

## Objects

Every object has a `type` and a `material`, and may have `"bvh": false` to keep it out of the
acceleration structure — useful only for objects far larger than everything else, like a floor
reaching to the horizon.

| `type` | Keys |
|---|---|
| `sphere` | `center`, `radius` |
| `quad` | `corner`, `u`, `v`: a parallelogram from `corner` with sides `u` and `v` |
| `box` | `min`, `max` (opposite corners), optional `rotate` (degrees around its vertical axis) |
| `pyramid` | `base` (centre of the base), `size` (side of the square base), `height` |
| `mesh` | `file` (OBJ), `base` (centre of its bottom), `height`, optional `rotate` (degrees around y), optional `smooth` (default `true`) |

Meshes are scaled to `height` and placed with the centre of their bottom on `base`. Vertex normals
are used if the file has them; otherwise they're computed (with `smooth: true`). Texture coordinates
(`vt`) are used by image textures.

## Errors

Mistakes are reported with where they are, for example:

```
Error: scenes/room.json: line 3, column 13: expected ':'
Error: scenes/room.json: objects[4]: missing "radius"
Error: scenes/room.json: material "glass": unknown material type "glas"
```
