idf_component_register(SRCS "lodepng.c" INCLUDE_DIRS ".")

# Keep the same LodePNGState layout for the decoder and its callers.
target_compile_definitions(${COMPONENT_LIB} PUBLIC
    LODEPNG_NO_COMPILE_DISK
    LODEPNG_NO_COMPILE_ENCODER
    LODEPNG_NO_COMPILE_ANCILLARY_CHUNKS
)
