###########################################################
#
# SBN mission build setup
#
# This file is evaluated as part of the "prepare" stage
# and can be used to set up prerequisites for the build,
# such as generating header files
#
###########################################################

# The list of header files that control the SBN configuration
set(SBN_MISSION_CONFIG_FILE_LIST
  sbn_extern_typedefs.h
  sbn_fcncode_values.h
  sbn_interface_cfg_values.h
  sbn_mission_cfg.h
  sbn_perfids.h
  sbn_msg.h
  sbn_msgdefs.h
  sbn_msgstruct.h
  sbn_tbl.h
  sbn_tbldefs.h
  sbn_tblstruct.h
  sbn_topicid_values.h
)

generate_configfile_set(${SBN_MISSION_CONFIG_FILE_LIST})

# NOTE: These have a direct mapping because the name of the subdir does not match the name of the module
set(SBNMOD_sbn_udp_PATH_MAP ${sbn_MISSION_DIR}/modules/protocol/udp)
set(SBNMOD_sbn_f_remap_PATH_MAP ${sbn_MISSION_DIR}/modules/filter/remap)

# Now search for requested modules
set(SBNMOD_MISSING_COUNT 0)
foreach(SBNMOD ${MISSION_SBN_MODULELIST})
  set (SBNMODFOUND ${SBNMOD_${SBNMOD}_PATH_MAP})
  if (NOT SBNMODFOUND)
    foreach(SBNMODSRC ${${SBNMOD}_SEARCH_PATH} ${MISSION_MODULE_SEARCH_PATH})
      if (NOT IS_ABSOLUTE "${SBNMODSRC}")
        set(SBNMODSRC "${MISSION_SOURCE_DIR}/${SBNMODSRC}")
      endif()
      if(IS_DIRECTORY "${SBNMODSRC}/${SBNMOD}")
        set(SBNMODFOUND "${SBNMODSRC}/${SBNMOD}")
        break()
      endif()
    endforeach()
  endif()
  if (SBNMODFOUND)
    get_filename_component(${SBNMOD}_MISSION_DIR "${SBNMODFOUND}" ABSOLUTE)
    list(APPEND EXPORT_VARLIST "${SBNMOD}_MISSION_DIR")
    message(STATUS "SBN Module '${SBNMOD}' found at ${${SBNMOD}_MISSION_DIR}")
  else()
    message("** SBN Module ${SBNMOD} NOT found **")
    math(EXPR SBNMOD_MISSING_COUNT "${SBNMOD_MISSING_COUNT} + 1")
  endif()
endforeach()

if (SBNMOD_MISSING_COUNT GREATER 0)
  message(FATAL_ERROR "Missing SBN modules")
endif()

# In case the SBN modules have their own global setup
foreach(SBNMOD ${MISSION_SBN_MODULELIST})
  include(${${SBNMOD}_MISSION_DIR}/mission_build.cmake OPTIONAL)
endforeach()
