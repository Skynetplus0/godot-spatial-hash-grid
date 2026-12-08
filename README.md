# Godot Spatial Hash Grid

A native C++ GDExtension for Godot 4 providing efficient spatial hashing and neighborhood queries for dynamic 3D objects.

**Version: 0.1.0 (Alpha)**

## Overview

Godot Spatial Hash Grid provides a physics-independent spatial indexing system designed for games and simulations involving large numbers of dynamic objects.

Potential applications include crowd simulation, enemy separation, boids, target selection, agent-based simulations, and proximity detection.

I implemented first in Gdscript easily but I want more performance so I try to implement in C++. Project Code tested with script in Godot 4.7 and passed tests in defined boundary but if you use in your project ,you must try it.


This is very initial version ,use it carefully!

## Features

- Native C++ implementation using GDExtension
- Custom SpatialHashGrid3D node
- Configurable cell size
- Sparse spatial hash grid
- Dual hash table architecture
- Average constant-time object registration and removal
- Swap-and-pop removal
- Radius queries with optional result limits
- K-nearest neighbor queries using a bounded max heap
- Batch position updates
- Invalid object cleanup
- GDScript integration

## Quick Start

Add a `SpatialHashGrid3D` node to your scene and configure its cell size.

```gdscript
@onready var grid: SpatialHashGrid3D = $SpatialHashGrid3D

func _ready():
    grid.register_object($Enemy)

func _physics_process(_delta):
    grid.update_all()
```

### Radius Query

```gdscript
var neighbors = grid.query_radius(
    global_position,
    5.0,
    10,
    self
)
```

Returns up to 10 objects within the specified radius. The results are not sorted by distance. Set the maximum result count to zero to retrieve all matching objects.

### K-Nearest Query

```gdscript
var nearest = grid.query_k_nearest(
    global_position,
    5.0,
    3,
    self
)
```

Returns up to three nearest objects within the specified radius, sorted by ascending distance.

## API

| Method | Description |
|---|---|
| register_object(object) | Registers an object |
| unregister_object(object) | Removes an object |
| update_object(object) | Updates an object's cell |
| update_all() | Updates all registered objects |
| query_radius(position, radius, max_neighbors, exclude) | Performs a radius query |
| query_k_nearest(position, radius, k, exclude) | Finds the K nearest objects within a radius |
| cleanup_invalid_objects() | Removes invalid object registrations |
| has_object(object) | Checks object registration |
| get_object_count() | Returns the number of registered objects |
| get_cell_count() | Returns the number of occupied cells |
| get_cell_key(position) | Returns the cell coordinates |
| clear_grid() | Clears the spatial index |

## Building from Source

Clone the repository with its submodules:

```sh
git clone --recursive https://github.com/Skynetplus0/godot-spatial-hash-grid.git
```

Build using SCons:

```sh
scons platform=windows target=template_debug arch=x86_64
```


## Installation

### Precompiled Addon (Windows x86_64)

1. Download the latest addon ZIP from the Releases page.
2. Extract the ZIP into the root directory of your Godot project.
3. Open or restart the Godot editor.
4. Add a `SpatialHashGrid3D` node to your scene.
5. Configure the cell size and start registering objects.

No C++ compiler, Python, or SCons installation is required.

### Platform Support

| Platform | Status |
|---|---|
| Windows x86_64 (single precision) | Supported in v0.1.0 |
| Linux | Planned |
| macOS | Planned |
| Android | Planned |
| Web | Not currently supported |

This is an early alpha release. Performance benchmarks and broader Godot version compatibility testing are planned.




## Current Limitations

- Early alpha release.
- Single-threaded implementation.
- Only 3D point-based spatial indexing is currently supported.
- Object positions must be updated before queries.
- Queries are based on node origins rather than collision geometry.
- Performance benchmarks and additional platform validation are planned.

## Roadmap

- SpatialHashGrid2D
- XZ planar spatial hashing
- Performance benchmarks
- Editor grid visualization
- Query batching
- Additional spatial query types
- Cross-platform releases

## License

MIT License.