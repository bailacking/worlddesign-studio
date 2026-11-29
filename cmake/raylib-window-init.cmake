cmake_minimum_required(VERSION 3.25)

function(replace_pinned_source path old new)
  file(READ "${SOURCE}/${path}" source)
  string(FIND "${source}" "${new}" applied)
  if(NOT applied EQUAL -1)
    return()
  endif()
  string(FIND "${source}" "${old}" found)
  if(found EQUAL -1)
    message(FATAL_ERROR "Recheck the raylib window initialization fix in ${path}")
  endif()
  string(REPLACE "${old}" "${new}" source "${source}")
  file(WRITE "${SOURCE}/${path}" "${source}")
endfunction()

# Backport the failed-context guard from raylib PR #4803 to the pinned 5.5 source.
replace_pinned_source(src/rcore.c "    InitPlatform();\n" [=[    if (InitPlatform() != 0)
    {
        TRACELOG(LOG_WARNING, "SYSTEM: Failed to initialize platform");
        return;
    }
]=])

if(APPLE_RUNTIME)
  # The first pixel-format attribute requires acceleration. Retry a legacy
  # context without that requirement on macOS guests without an accelerated GPU.
  replace_pinned_source(src/external/glfw/src/nsgl_context.m
    "        [[NSOpenGLPixelFormat alloc] initWithAttributes:attribs];\n"
    [=[        [[NSOpenGLPixelFormat alloc] initWithAttributes:attribs];
    if (window->context.nsgl.pixelFormat == nil && ctxconfig->major <= 2)
        window->context.nsgl.pixelFormat =
            [[NSOpenGLPixelFormat alloc] initWithAttributes:attribs + 1];
]=])
endif()
