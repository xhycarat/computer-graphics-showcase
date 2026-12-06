# OpenGL Mesh Viewer

An interactive viewer for imported meshes with a perspective camera, editable model transforms, an optional text overlay, and a running triangle count. The original program was developed for the first Computer Graphics assignment.

## Try it

Build the repository and start `mesh_viewer`. CMake copies the included textured sample next to the executable. To inspect another mesh, pass a local OBJ path. Keep the OBJ, its MTL file, and referenced textures together so the material can be resolved.

```powershell
.\build\Release\mesh_viewer.exe "path\to\model.obj"
```

| Input | Action |
| --- | --- |
| Left / right / middle mouse drag | Rotate / translate / scale the model |
| Mouse wheel | Zoom |
| W, A, S, D | Move the camera |
| Arrow keys and Page Up / Page Down | Translate the model along the three axes |
| 1, 2, 3 and + / − | Rotate the model along each axis and change its scale |
| R / Shift + R | Reset the camera / model |
| H / Escape | Toggle help / close |

## How it works

Assimp reads the scene hierarchy and triangulates mesh faces. The viewer uploads vertex positions, normals, UVs and indices to OpenGL buffers, then draws each mesh with the associated textures. The fragment shader combines ambient, diffuse, and specular terms. GLM handles camera and model transforms, and FreeType supplies glyphs for the overlay.

The preview in the main README was captured from the original course demo using Cottage Free by Gerhald3D. The repository includes a separate, original sample model for a fresh checkout.
