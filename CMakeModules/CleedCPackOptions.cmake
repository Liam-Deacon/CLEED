# read by cpack for each kind of package: an archive has one folder, the others begin with /usr
if(CPACK_GENERATOR MATCHES "^(TGZ|ZIP)$")
    set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY ON)
endif()
