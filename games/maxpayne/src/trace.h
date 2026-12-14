// Developer diagnostics that know Max Payne's engine (see trace.cpp); the rest is core/devtrace.h. All of it is off unless developer mode is on.
#pragma once
#include "devtrace.h"

void trace_aspect_poll();            // logs the game's aspect-ratio globals and applies the `ws` / `x4x3` / `hack` / `adj` / `rt` test properties
void trace_install_size_hooks();    // logs PPRenderTarget::Initialize and SafeSetViewport
void trace_install_engine_hooks();   // frame-structure, renderScene and graphic-novel logging hooks, input probes
