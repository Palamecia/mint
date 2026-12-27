project(share)

configure_file("${CMAKE_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_SOURCE_DIR}/vscode/LICENSE" COPYONLY)

# TODO install syntax file
add_custom_target(kate-syntax
	SOURCES
	kate/mint.xml
)
add_custom_target(subl-syntax
	SOURCES
	subl/Mint.sublime-syntax
)
add_custom_target(vscode-syntax
	SOURCES
	vscode/syntaxes/mint.tmLanguage.json
)

find_package(lunasvg CONFIG REQUIRED)
find_package(Stb REQUIRED)

add_executable(make-icon tools/make-icon.cpp)
target_include_directories(make-icon PRIVATE ${Stb_INCLUDE_DIR})
target_link_libraries(make-icon PRIVATE lunasvg::lunasvg)

set(MINT_SVG "${CMAKE_CURRENT_SOURCE_DIR}/icons/mint.svg")
set(ICONS_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/icons")
set(VSCODE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/vscode/images/mint-icon.png")
set(ICON_SIZES 16 32 48 64 128 256 512)

set(GENERATED_PNGS "")
foreach(SIZE ${ICON_SIZES})
    list(APPEND GENERATED_PNGS "${ICONS_OUTPUT_DIR}/mint-${SIZE}.png")
endforeach()

add_custom_command(
    OUTPUT ${GENERATED_PNGS} "${VSCODE_ICON}"
    COMMAND make-icon "${MINT_SVG}" "${ICONS_OUTPUT_DIR}" ${ICON_SIZES}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/vscode/images"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${ICONS_OUTPUT_DIR}/mint-128.png" "${VSCODE_ICON}"
    DEPENDS make-icon "${MINT_SVG}"
    COMMENT "Generating Mint PNG icons with make-icon"
    VERBATIM
)

add_custom_target(mint_icons ALL DEPENDS ${GENERATED_PNGS} "${VSCODE_ICON}")

install(
    FILES ${GENERATED_PNGS}
    COMPONENT runtime DESTINATION ${MINT_DATA_INSTALL_DIR}/icons/mint
)
