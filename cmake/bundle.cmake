# The Finder shows a program's own icon only when its file has the bundle bit, and Rez
# cannot set it. After add_application(NAME ...):
#   include(${GAMEKIT_DIR}/cmake/bundle.cmake)
#   gk_bundle_bit(NAME)         NAME.bin has it; the disk image and the others have not
include_guard()
set(GK_BUNDLE_BIT ${CMAKE_CURRENT_LIST_DIR}/../tools/set-bundle-bit.sh)

function(gk_bundle_bit name)
    add_custom_target(${name}_bundle ALL COMMAND sh ${GK_BUNDLE_BIT} ${name}.bin VERBATIM)
    add_dependencies(${name}_bundle ${name}_APPL)
endfunction()
