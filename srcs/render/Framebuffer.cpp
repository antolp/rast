//Framebuffer class implementation

#include "Framebuffer.hpp"
#include <algorithm>
#include <stdexcept>
#include <iostream>


namespace rst {

Framebuffer::Framebuffer(int w, int h) :  
	w_(w) , h_(h) , color_() , depth_()
{
	if (w <= 0 || h <= 0) {
		throw std::runtime_error("Framebuffer: width/height must be > 0");
	}

	color_.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
	depth_.resize(static_cast<size_t>(w) * static_cast<size_t>(h));

	clearColor(0xFF000000u);
	clearDepth(1.0f);
}

void Framebuffer::clearColor(Color32 argb)
{
	std::fill(color_.begin(), color_.end(), argb);
}

void Framebuffer::clearDepth(float d)
{
	std::fill(depth_.begin(), depth_.end(), d);
}

void Framebuffer::setPixel(int x, int y, Color32 argb)
{
	if (x < 0 || y < 0 || x >= w_ || y >= h_)
		return;

	const int idx = y * w_ + x;
	color_[static_cast<size_t>(idx)] = argb;
}

void Framebuffer::visualizeDepthToColor()
{
	const size_t n = depth_.size();
	float minZ =  1e30f;
	float maxZ = -1e30f;
	size_t written = 0;
	
	for (size_t i = 0; i < depth_.size(); ++i) {
		const float z = depth_[i];
		if (!(z == z)) 
			continue;		//NaN
		if (z < 1.0f) {		//written
			++written;
			if (z < minZ) minZ = z;
			if (z > maxZ) maxZ = z;
		}
	}

	//get range
	float range;
	if (written > 0 && maxZ > minZ)
		range = (maxZ - minZ);
	else
		range = 1.0f;
	
	for (size_t i = 0; i < n; ++i)
	{
		const float z = depth_[i];	
		//nan (happens on absurd camera attribute, fun)
		if (!(z == z)) {
			color_[i] = 0xFFFFFF00u;
			continue;
		}
		// //clear depth (no hit)
		// if (z >= 1.0f) {
		// 	color_[i] = 0xFFFF00FFu; // magenta
		// 	continue;
		// }
		//out of range
		if (z < 0.0f) {
			color_[i] = 0xFFFF0000u; // red
			continue;
		}
		if (z > 1.0f) {
			color_[i] = 0xFF0000FFu; // blue
			continue;
		}
		float t = (z - minZ) / range; //t in [0..1] across this frame's depth span
		if (t < 0.0f) t = 0.0f;
		if (t > 1.0f) t = 1.0f;

		// Near = white, far = black (after rescale)
		int iv = (int)((1.0f - t) * 255.0f + 0.5f);
		if (iv < 0) iv = 0;
		if (iv > 255) iv = 255;

		color_[i] = 0xFF000000u | ((Color32)iv << 16) | ((Color32)iv << 8) | (Color32)iv;
	}
}
void Framebuffer::visualizeDepthToColorRescaled()
{
	// 1) find min/max among pixels that were written (depth < 1)
	float minZ =  1e30f;
	float maxZ = -1e30f;
	size_t written = 0;

	for (size_t i = 0; i < depth_.size(); ++i) {
		const float z = depth_[i];
		if (!(z == z)) continue;      // ignore NaN
		if (z < 1.0f) {               // written
			++written;
			if (z < minZ) minZ = z;
			if (z > maxZ) maxZ = z;
		}
	}

	// Avoid divide by zero if everything is the same depth
	const float range = (written > 0 && maxZ > minZ) ? (maxZ - minZ) : 1.0f;

	// 2) visualize
	for (size_t i = 0; i < depth_.size(); ++i)
	{
		const float z = depth_[i];

		if (!(z == z)) { color_[i] = 0xFFFFFF00u; continue; } // NaN = yellow
		// if (z >= 1.0f)  { color_[i] = 0xFFFF00FFu; continue; } // clear = magenta
		if (z < 0.0f)   { color_[i] = 0xFFFF0000u; continue; } // <0 = red
		if (z > 1.0f)   { color_[i] = 0xFF0000FFu; continue; } // >1 = blue

		float t = (z - minZ) / range;      // t in [0..1] across *this frame's* depth span
		if (t < 0.0f) t = 0.0f;
		if (t > 1.0f) t = 1.0f;

		// Near = white, far = black (after rescale)
		int iv = (int)((1.0f - t) * 255.0f + 0.5f);
		if (iv < 0) iv = 0;
		if (iv > 255) iv = 255;

		color_[i] = 0xFF000000u | ((Color32)iv << 16) | ((Color32)iv << 8) | (Color32)iv;
	}
}


Framebuffer::DepthStats Framebuffer::computeDepthStats() const
{
	DepthStats s;
	s.minZ =  1e30f;
	s.maxZ = -1e30f;
	s.written = s.clear = s.neg = s.pos = s.nan = 0;

	const size_t n = depth_.size();
	for (size_t i = 0; i < n; ++i)
	{
		const float z = depth_[i];

		if (!(z == z)) { ++s.nan; continue; }

		if (z >= 1.0f) ++s.clear; else ++s.written;
		if (z < 0.0f) ++s.neg;
		if (z > 1.0f) ++s.pos;

		if (z < s.minZ) s.minZ = z;
		if (z > s.maxZ) s.maxZ = z;
	}

	if (s.nan == n) { s.minZ = 0.f; s.maxZ = 0.f; }
	if (s.written == 0) { s.minZ = 1.f; s.maxZ = 1.f; }

	return s;
}


void Framebuffer::depthTestAndWrite(int x, int y, float z, Color32 argb)
{
	// debug: NaN check
	// if (!(z == z)) { ++dbg_nanCount; return; }

	// debug: range check (don’t return, just count)
	// if (z < 0.0f || z > 1.0f) ++dbg_outRangeCount;

	//bounds
	if (x < 0 || y < 0 || x >= w_ || y >= h_)
		return;

	//not sure if early return is mandatory
	// if (z < 0.0f || z > 1.0f)
	//     return;

	const size_t idx = static_cast<size_t>(y) * static_cast<size_t>(w_) + static_cast<size_t>(x);

	//depth test
	if (z < depth_[idx])
	{
		// ++dbg_passCount;
		// std::cout << "afoplkijfajhklofasjhkoi \n";
		depth_[idx] = z;
		// color_[idx] = argb;
		Framebuffer::setPixel(x, y, argb);
		// color_[static_cast<size_t>(idx)] = argb;
	}
	// if (z < depth_[idx])
	// {
	// 	++dbg_passCount;
	// 	depth_[idx] = z;

	// 	float zz = z;
	// 	if (zz < 0.0f) zz = 0.0f;
	// 	if (zz > 1.0f) zz = 1.0f;

	// 	int iv = (int)((1.0f - zz) * 255.0f + 0.5f);
	// 	if (iv < 0) iv = 0;
	// 	if (iv > 255) iv = 255;

	// 	color_[idx] = 0xFF000000u | ((Color32)iv << 16) | ((Color32)iv << 8) | (Color32)iv;
	// }
}

}

// // FUTURE HOT SPOT
// inline void depthTestAndWriteIdx(int idx, float z, Color32 argb)
// {
//     if (z < depth_[idx]) { depth_[idx] = z; color_[idx] = argb; }
// 					fb.setPixel(x, y, interp);

// }
