# CPU Ray Tracer

A small ray tracer that renders two colored spheres inside a room. It traces camera rays against analytic spheres and planes, casts shadow rays towards a light, and recursively reflects rays from reflective materials.

## Render a frame

```powershell
.\build\Release\cpu_ray_tracer.exe --render-ppm scene.ppm
```

This writes a binary PPM image using the same CPU renderer as the interactive application. The preview in the root README was produced by this command.

## Explore interactively

Open `cpu_ray_tracer` with no arguments to use the FreeGLUT viewer.

| Input | Action |
| --- | --- |
| W, A, S, D / Q, E | Move the camera in the scene |
| Mouse drag | Rotate the view |
| I, K, J, L and + / − | Change the light position and intensity |
| 1, 2, 3 | Switch render quality |
| R / H | Reset the scene / show help |

The room, light, and material parameters are defined in [main.cpp](main.cpp). The interactive viewer presents the rendered pixel buffer. The scene implementation originated in the third Computer Graphics assignment.
