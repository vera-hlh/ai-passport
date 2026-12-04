cmake_minimum_required(VERSION 3.16)

# Release metadata: edition is the word-list edition (v1, v2, ...), revision is
# the minor number inside that edition (0 for v2.0, 1 for v2.1, ...).
set(SLOWLY_EDITION "v2" CACHE STRING "Word-list edition")
set(SLOWLY_REVISION "0" CACHE STRING "Revision within the edition")
set(SLOWLY_VERSION "${SLOWLY_EDITION}.${SLOWLY_REVISION}")
set(PROJECT_VER "${SLOWLY_VERSION}")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(FoloToy-AI-Passport)




