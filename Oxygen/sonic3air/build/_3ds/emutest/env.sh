# Paths for the emulator test scripts (sourced by them); override any of these in the environment
EMU_DIR=${EMU_DIR:-/home/user/emu}				# Emulator, RetroArch config, results
TOOLS_DIR=${TOOLS_DIR:-/home/user/tools}		# makerom
EMUTEST_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BUILD_3DS_DIR=$(cd "$EMUTEST_DIR/.." && pwd)
SD_DIR=$EMU_DIR/ra/saves/Azahar/Azahar/sdmc
GAME_DIR=$SD_DIR/3ds/sonic3air
RESULTS_DIR=$EMU_DIR/results
LOG_DIR=${LOG_DIR:-$EMU_DIR/logs}
