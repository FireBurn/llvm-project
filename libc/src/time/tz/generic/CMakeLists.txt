add_object_library(
  zone_source
  SRCS
    zone_source.cpp
  DEPENDS
    libc.src.__support.macros.config
    libc.src.time.tz.zone_source_header
)
