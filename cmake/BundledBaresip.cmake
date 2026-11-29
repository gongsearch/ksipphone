# Optional: build a private, static baresip (with libre) and ship it with KSipPhone.
# Used for distributions whose baresip is too old (Debian/Ubuntu ship 1.1) - see KSIPPHONE_BUNDLE_BARESIP.
include(ExternalProject)

set(KSIPPHONE_BARESIP_TAG "v4.6.0" CACHE STRING "re/baresip release to bundle")
set(KSIPPHONE_BARESIP_MODULES "g711;g722;opus;amr;l16;pipewire;auconv;auresamp;srtp;menu;mwi;contact;presence;ctrl_tcp;netroam;webrtc_aec"
    CACHE STRING "baresip modules to build in (missing optional libraries are skipped by baresip)")
option(KSIPPHONE_BUNDLE_AMR "Build AMR/AMR-WB (opencore-amr + vo-amrwbenc, static) into the bundled baresip" ON)
set(_bundle "${CMAKE_BINARY_DIR}/bundled-baresip")
string(REPLACE ";" "|" _mods "${KSIPPHONE_BARESIP_MODULES}")

# AMR-WB needs the VisualOn encoder, which most distributions (e.g. Arch) do not package;
# both libraries are built static + PIC into the bundle, baresip's FindAMR picks them up via AMR_HINTS.
set(_amr_deps "")
if (KSIPPHONE_BUNDLE_AMR)
    foreach(_lib IN ITEMS opencore-amr vo-amrwbenc)
        if (_lib STREQUAL "opencore-amr")
            set(_url https://downloads.sourceforge.net/project/opencore-amr/opencore-amr/opencore-amr-0.1.6.tar.gz)
            set(_sha 483eb4061088e2b34b358e47540b5d495a96cd468e361050fae615b1809dc4a1)
            set(_byproducts ${_bundle}/lib/libopencore-amrnb.a ${_bundle}/lib/libopencore-amrwb.a)
        else()
            set(_url https://downloads.sourceforge.net/project/opencore-amr/vo-amrwbenc/vo-amrwbenc-0.1.3.tar.gz)
            set(_sha 5652b391e0f0e296417b841b02987d3fd33e6c0af342c69542cbb016a71d9d4e)
            set(_byproducts ${_bundle}/lib/libvo-amrwbenc.a)
        endif()
        ExternalProject_Add(bundled_${_lib}
            URL ${_url}
            URL_HASH SHA256=${_sha}
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            CONFIGURE_COMMAND <SOURCE_DIR>/configure --prefix=${_bundle} --enable-static --disable-shared --with-pic
            BUILD_COMMAND make
            INSTALL_COMMAND make install
            BUILD_BYPRODUCTS ${_byproducts}
        )
        list(APPEND _amr_deps bundled_${_lib})
    endforeach()
endif()

ExternalProject_Add(bundled_re
    URL https://github.com/baresip/re/archive/refs/tags/${KSIPPHONE_BARESIP_TAG}.tar.gz
    CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=${_bundle}
               -DLIBRE_BUILD_SHARED=OFF -DLIBRE_BUILD_STATIC=ON -DCMAKE_POSITION_INDEPENDENT_CODE=ON
               "-DCMAKE_C_FLAGS=-Wno-error=incompatible-pointer-types -Wno-deprecated-declarations"
    BUILD_BYPRODUCTS ${_bundle}/lib/libre.a
)
ExternalProject_Add(bundled_baresip
    DEPENDS bundled_re ${_amr_deps}
    URL https://github.com/baresip/baresip/archive/refs/tags/${KSIPPHONE_BARESIP_TAG}.tar.gz
    LIST_SEPARATOR |
    CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=${_bundle} -DCMAKE_PREFIX_PATH=${_bundle}
               -DSTATIC=ON -DMODULES=${_mods} -DAMR_HINTS=${_bundle}
    BUILD_BYPRODUCTS ${_bundle}/bin/baresip
)
add_dependencies(ksipphone bundled_baresip)
set(KSIPPHONE_STATIC_BARESIP_MODULES "${KSIPPHONE_BARESIP_MODULES}" CACHE STRING "" FORCE)

# installed privately; KSipPhone finds it through the compiled-in paths below
set(_privdir "${KDE_INSTALL_LIBDIR}/ksipphone")
install(PROGRAMS ${_bundle}/bin/baresip DESTINATION ${_privdir})
install(DIRECTORY ${_bundle}/share/baresip/ DESTINATION ${KDE_INSTALL_DATADIR}/ksipphone/baresip FILES_MATCHING PATTERN "*.wav")
set(BARESIP_EXECUTABLE "${CMAKE_INSTALL_PREFIX}/${_privdir}/baresip" CACHE FILEPATH "" FORCE)
set(BARESIP_MODULE_PATH "${CMAKE_INSTALL_PREFIX}/${_privdir}/modules" CACHE PATH "" FORCE) # static build: unused
if (APPLE)
    # inside KSipPhone.app: Contents/MacOS/baresip, sounds in Contents/Resources/baresip (relative to the executable)
    set(BARESIP_SHARE_PATH "../Resources/baresip" CACHE PATH "" FORCE)
else()
    set(BARESIP_SHARE_PATH "${CMAKE_INSTALL_PREFIX}/${KDE_INSTALL_DATADIR}/ksipphone/baresip" CACHE PATH "" FORCE)
endif()
