//includes/rst/SdlContext.hpp
#ifndef RST_SDLCONTEXT_HPP
#define RST_SDLCONTEXT_HPP

#include "utils/NonCopyable.hpp"

namespace rst {

class SdlContext : private NonCopyable {
public:
	//explicit: prevent implicit conversion from flags (unsigned int) to SdlContext
	//(must construct intentionally)
	explicit SdlContext(unsigned int sdlInitFlags);
	~SdlContext();
};

}

#endif
