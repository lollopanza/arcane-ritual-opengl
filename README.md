# Arcane Ritual

**C++17 · OpenGL 3.3 Core · GLSL 330 · Windows x64**

Collect five runes, dodge the spirits and return to the center of the arena to complete the ritual. Your last movement sets the direction of your next spell, so you can stop to cast or turn to fire while retreating.

![Arcane Ritual gameplay](docs/arena.png)

I built this 2D arcade game for a computer graphics midterm. The most interesting challenge was getting curved, animated silhouettes and soft lighting out of a small set of geometric primitives.

## From curves to pixels

1. **Shape the silhouettes.** The flames and spirits each have their own outline. [Cubic Hermite interpolation](ArcaneRitual/src/graphics/HermiteCurve.cpp) uses control points and tangents to sample the curves. [Ear clipping](ArcaneRitual/src/graphics/Triangulation.cpp) turns each concave outline into triangles the GPU can draw.
2. **Animate the character.** The wizard shares three meshes across independently transformed body parts. Spells spawn at the transformed staff tip, so their starting position follows the swing of the staff.
3. **Light the scene.** The [renderer](ArcaneRitual/src/graphics/Renderer.cpp) extracts bright areas and blurs them for bloom. The [composite shader](ArcaneRitual/shaders/postprocess.frag) combines the glow with the scene and adds a red vignette when the wizard takes damage. The HUD is drawn last to keep the counters sharp.

## Run locally

Requires Windows x64, an OpenGL 3.3 Core driver and Visual Studio 2022 (17.8+) or 2026 with **Desktop development with C++** and a Windows SDK. GLFW, GLAD and GLM are included in [external](external).

~~~powershell
git clone https://github.com/lollopanza/arcane-ritual-opengl.git
cd arcane-ritual-opengl
.\avvia.cmd
~~~

The script builds and launches the Debug configuration. For a Release build, open **ArcaneRitual.sln**, select **Release | x64** and press **Ctrl+F5**. The build copies the shaders and GLFW runtime alongside the executable.

| Input | Action |
| --- | --- |
| W A S D | Move and aim, including diagonals |
| Space | Cast once per press, with a 0.3 s cooldown |
| E | Complete the ritual at the center after collecting all five runes |
| Esc | Quit |

[Game logic](ArcaneRitual/src/game/Game.cpp) · [Shader sources](ArcaneRitual/shaders) · [Guida tecnica in italiano](GUIDA.md)

Developed by Ruggero Facchini.
