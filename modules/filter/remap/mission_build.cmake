###########################################################
#
# SBN mission build setup
#
# This file is evaluated as part of the "prepare" stage
# and can be used to set up prerequisites for the build,
# such as generating header files
#
###########################################################

# This SBN module has its own config table
set(SBN_REMAP_MISSION_CONFIG_FILE_LIST
  sbn_remap_tbl.h
  sbn_remap_tbldefs.h
  sbn_remap_tblstruct.h
)

generate_configfile_set(${SBN_REMAP_MISSION_CONFIG_FILE_LIST})
