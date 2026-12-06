# Quaternion Motion Paths

A desktop animation viewer for comparing translation and orientation interpolation. The cube, coordinate axes, path guides, and live trail make the transform at each point visible.

## Explore the demo

| Input | Action |
| --- | --- |
| 1 | Translation across two keyframes |
| 2 | Rotation in place |
| 3 | Combined translation and rotation |
| 4 | Multi-point path |
| 5 | Spiral path |
| Space / R | Play or pause / reset |
| I / L | Switch between SLERP and normalized LERP / toggle looping |
| S, P, A, T | Toggle endpoint guides, the planned path, axes, and the motion trail |
| Up / Down | Change playback speed |
| Mouse drag / wheel | Orbit the camera / zoom |

Start `motion_paths` after building from the [root instructions](../README.md). Choose a mode, press Space, and switch interpolation modes on the same path to compare how the cube turns.

Position uses linear interpolation with a smoothstep time curve. Orientation uses unit quaternions and switches between spherical linear interpolation (SLERP) and normalized linear interpolation (LERP). The cube transform is assembled from the current position and orientation on each frame. This project originated in the second Computer Graphics assignment.
