set COMPILER_OPTS=/Ot
set LINKER_OPTS=/subsystem:windows /machine:x64 kernel32.lib user32.lib gdi32.lib opengl32.lib
cc %COMPILER_OPTS% rgb.c %LINKER_OPTS%
cc %COMPILER_OPTS% indexed.c %LINKER_OPTS%
cc %COMPILER_OPTS% noise.c %LINKER_OPTS%
del *.obj
