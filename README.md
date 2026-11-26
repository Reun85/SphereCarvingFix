# Sphere Carving - Fix

This repository is a fix for the official code of the 2025 SIGGRAPH paper *Sphere Carving: Bounding Volumes for Signed Distance Fields*.

The original code only used the bounding surface for rendering if you chose "SDF + Bound", and that mode also showed the mesh in a see-through color. This was unintuitive and added overhead. Furthermore, the way their own representation was used was convoluted and had a large overhead: after calculating the exclusion spheres, they computed the mesh surface, then extracted only a set of bounding half-spaces, which they rendered indirectly on the GPU. We replaced this by simply rendering the generated mesh with the normal GPU rasterization pipeline.

Different render modes are available:
- SDF: only the implicit shape.
- Carved: the carved volume (initial sphere minus all carving spheres), using their half-space implementation.
- Bound: the full convex bounding volume (intersection of all half-spaces of the convex hull).
- SDF + Bound (half-spaces): their original implementation, without the see-through bound.
- SDF + Bound (mesh): our fixed implementation.
- Mesh: only the bounding mesh.
- SDF + Box: the scene rendered with a single (not tight) bounding box.

---

The original README follows:

# Sphere Carving

This is the code release repository for the 2025 SIGGRAPH paper *Sphere Carving: Bounding Volumes for Signed Distance Fields*. 
Note that this implementation differs from the one presented in the paper.

![](images/teaser.jpg)

[Project page](https://aparis69.github.io/SphereCarving/index.html)

[Video](https://aparis69.github.io/SphereCarving/documents/video.mp4)

## Compile

Clone the repository using:
```
git clone https://github.com/H-Schott/SphereCarvingRelease.git
```

Can be compiled on Windows, MacOS and Linux using the CMake file. 
This demo requires OpenGl 3.3 or higher.

On Linux, additional packages may be required:
```
libxi-dev libxcursor-dev libxinerama-dev libxrandr-dev
```

On MacOS and Linux, the executable file will be generated in your build folder at *build/bin/main*.
On Windows, a Visual Studio project will be generated. You might need to select *main* as the startup project inside VS.

## Workflow

![](images/shape_selection.png)

Several built-in shapes can be selected using the combo box.
Adding new shapes can be done by editing *sdf.h* and *sdf.cpp*.

![](images/render_mode_selection.png)

Different render modes are available:
- SDF: only the implicit shape
- Carved: carved volume (initial sphere minus all carving spheres)
- Bound: full convex bounding volume (intersection of every half spaces of the convex hull)
- SDF + Bound: both the implicit shape and its bound

By default, the carved volume and bound are initialized with 1 iteration of Sphere Carving.

![](images/carving_commands.png)

The carving process can be reset, iterated, or completed by clicking the relevant buttons. For some models, the process might take a few seconds.

## License and Citation
```
@article{schott2025,
	title = {Sphere Carving: Bounding Volumes For Signed Distance Fields},
	author = {Schott, Hugo and Thonat, Theo and Lambert, Thibaud and Guérin, Eric and Galin, Eric and Paris, Axel},
	journal = {ACM Transaction on Graphics (SIGGRAPH '25 Conference Proceedings)},
	publisher = {ACM},
	year = {2025},
	number = {44},
	volume = {4}
}
```
This code is released under MIT License.
