#ifndef RST_FRAMEBUFFER_HPP
#define RST_FRAMEBUFFER_HPP

#include "utils/NonCopyable.hpp"
#include "utils/Types.hpp"
#include <vector>
#include <iostream>



namespace rst {

class Framebuffer : private NonCopyable {
public:
	//typedef unsigned int Color32; //assume 32-bit
	//OLD STUFF, DEPRECATED BY SCOPETIMER RAII OBJ
	// mutable int dbg_passCount;
	// mutable int dbg_nanCount;
	// mutable int dbg_oobCount;
	// mutable int dbg_outRangeCount;

	Framebuffer(int w, int h);

	int width()  const { return w_; }
	int height() const { return h_; }

	Color32*       colorData()       { return &color_[0]; }
	const Color32* colorData() const { return &color_[0]; }

	float*       depthData()       { return &depth_[0]; }
	const float* depthData() const { return &depth_[0]; }

	int	pitchBytes() const { return w_ * (int)sizeof(Color32); }

	void clearColor(Color32 argb);
	void clearDepth(float d);

	void visualizeDepthToColor() ;
	void visualizeDepthToColorRescaled() ;

	struct DepthStats {
		float minZ;
		float maxZ;
		size_t written;   // depth < 1
		size_t clear;     // depth >= 1
		size_t neg;       // z < 0
		size_t pos;       // z > 1
		size_t nan;
	};

	DepthStats computeDepthStats() const;

	//debug-safe setter (should add unchecked versions for hot loops later)
	void setPixel(int x, int y, Color32 argb);

	void depthTestAndWrite(int x, int y, float z, Color32 argb);

	inline void depthTestAndWriteUnchecked(int idx, float z, Color32 argb)
	{
		if (z < depth_[(long long unsigned int)idx]) { 
			depth_[(long long unsigned int)idx] = z; 
			color_[(long long unsigned int)idx] = argb; 
			// std::cout << "1 \n";
			if ((size_t)idx >= depth_.size()) {
    			std::cout << "OOB idx=" << idx << " size=" << depth_.size() << "\n";
    		return;
}
		}
	}
	

private:
	int w_;
	int h_;
	std::vector<Color32> color_;
	std::vector<float>   depth_;
};

}

#endif
