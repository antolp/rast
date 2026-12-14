
- Implement a ""classic"" rasterization graphics pipeline running in CPU:

`model -> world -> view -> clip -> NDC -> viewport -> triangle setup -> raster -> depth test -> shade -> write framebuffer`

- have the program render in realtime (40 ~ 50ms of frametime at most), at an "acceptable" resolution (e.g. 800*600)
- the previous point may mean using mutlithreading along with lots of optimizations, so not exaustive :
	- tile-based rasterization for threading
	- backface culling
	- view frustum clipping
	- Early Z / depth test (reject pixels before shading)
I still don't fully understand these but maybe also :
	- Edge-function rasterization with incremental evaluation (no per-pixel barycentric recompute ?)
	- Fixed-point inner loop (custom Fixed:: class ?)
	- anything you can think of !

	
input
- have toggleable shading featuring :
	- one or multiple light sources
	- shadows through shadowmaps
	- textures (meaning uv-mapping) and skyboxes
	- reflection through cubemaps (though one, we will tackle that later)
	- fresnel (schlick's approximation)
