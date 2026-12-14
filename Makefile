CXX			?= clang++
CFLAG		= -Wpedantic -Wconversion -Wsign-conversion -Wshadow

CXXFLAGS	= $(CFLAG) -std=c++20 -g3 -O3 -fno-omit-frame-pointer \
			-I includes -I includes/math -I includes/utils -I includes/hardware -I includes/UI

SDL_CONFIG ?= sdl2-config
SDL_CFLAGS := $(shell $(SDL_CONFIG) --cflags 2>/dev/null)
SDL_LIBS   := $(shell $(SDL_CONFIG) --libs   2>/dev/null)

CXXFLAGS += $(SDL_CFLAGS)
LDLIBS   := $(SDL_LIBS) -mconsole

ASANFLAGS	= -fsanitize=address,undefined -fno-sanitize-recover=all

EXEEXT := $(if $(filter Windows_NT,$(OS)),.exe,)
NAME   := rst$(EXEEXT)

SRC			=	srcs/main.cpp srcs/hardware/SdlContext.cpp srcs/hardware/SdlWindow.cpp \
				srcs/render/Framebuffer.cpp srcs/render/Renderer.cpp srcs/render/RenderText.cpp \
				srcs/render/RenderRast.cpp \
				srcs/scene/Camera.cpp srcs/scene/Mesh.cpp \
				srcs/UI/DebugUI.cpp srcs/UI/InfoUI.cpp

OBJDIR		= .obj
OBJ			= $(patsubst srcs/%.cpp,$(OBJDIR)/%.o,$(SRC))

ASAN_OBJDIR	= .obj/asan
ASAN_OBJ	= $(patsubst srcs/%.cpp,$(ASAN_OBJDIR)/%.o,$(SRC))
ASAN_NAME := $(NAME)_asan$(EXEEXT)

all: $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

asan: $(ASAN_NAME)

$(ASAN_NAME): $(ASAN_OBJ)
	$(CXX) $(CXXFLAGS) $(ASANFLAGS) $^ -o $@ $(LDLIBS)

$(OBJDIR)/%.o: srcs/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ASAN_OBJDIR)/%.o: srcs/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(ASANFLAGS) -c $< -o $@

clean:
	rm -rf .obj

fclean: clean
	rm -f $(NAME) $(ASAN_NAME)

re: fclean all
.PHONY: all asan clean fclean re

