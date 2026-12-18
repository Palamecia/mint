project(mintify)

add_custom_target(mint-script-mintify SOURCES main.mn)

install(PROGRAMS main.mn COMPONENT runtime DESTINATION ${MINT_SCRIPTS_INSTALL_DIR}/mintify)
