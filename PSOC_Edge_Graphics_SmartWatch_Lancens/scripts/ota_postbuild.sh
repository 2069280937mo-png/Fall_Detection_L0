#!/bin/bash

FLASHMAP_MAKEFILE=$1

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/../build"

if [[ -z "$FLASHMAP_MAKEFILE" ]]; then
    echo "Error: Flashmap Makefile not provided"
    exit 1
fi

if [[ ! -e "$FLASHMAP_MAKEFILE" ]]; then
    if [[ -e "${SCRIPT_DIR}/${FLASHMAP_MAKEFILE}" ]]; then
        FLASHMAP_MAKEFILE="${SCRIPT_DIR}/${FLASHMAP_MAKEFILE}"
    fi
fi

if [[ ! -e "$FLASHMAP_MAKEFILE" ]]; then
    echo "Error: Flashmap Makefile can't be found"
    exit 1
fi

source <(tr -d '\r' < "$FLASHMAP_MAKEFILE")

APP_BUILD_VERSION="${APP_BUILD_VERSION//$'\r'/}"
APP_1_NAME="${APP_1_NAME//$'\r'/}"
APP_2_NAME="${APP_2_NAME//$'\r'/}"
APP_3_NAME="${APP_3_NAME//$'\r'/}"

FLASH_AREA_IMG_1_SECONDARY_START="${FLASH_AREA_IMG_1_SECONDARY_START:-${FLASH_AREA_IMG_1_SECONDARY_OFFSET}}"
FLASH_AREA_IMG_2_SECONDARY_START="${FLASH_AREA_IMG_2_SECONDARY_START:-${FLASH_AREA_IMG_2_SECONDARY_OFFSET}}"
FLASH_AREA_IMG_3_SECONDARY_START="${FLASH_AREA_IMG_3_SECONDARY_START:-${FLASH_AREA_IMG_3_SECONDARY_OFFSET}}"

FLASH_AREA_IMG_1_SECONDARY_START="${FLASH_AREA_IMG_1_SECONDARY_START//$'\r'/}"
FLASH_AREA_IMG_2_SECONDARY_START="${FLASH_AREA_IMG_2_SECONDARY_START//$'\r'/}"
FLASH_AREA_IMG_3_SECONDARY_START="${FLASH_AREA_IMG_3_SECONDARY_START//$'\r'/}"

APP_1_BIN_PATH="${BUILD_DIR}/${APP_1_NAME}.bin"
APP_2_BIN_PATH="${BUILD_DIR}/${APP_2_NAME}.bin"
APP_3_BIN_PATH="${BUILD_DIR}/${APP_3_NAME}.bin"

if [[ ! -f "$APP_1_BIN_PATH" ]]; then
    echo "Error: APP_1 bin not found: $APP_1_BIN_PATH"
    exit 1
fi
if [[ ! -f "$APP_2_BIN_PATH" ]]; then
    echo "Error: APP_2 bin not found: $APP_2_BIN_PATH"
    exit 1
fi
if [[ ! -f "$APP_3_BIN_PATH" ]]; then
    echo "Error: APP_3 bin not found: $APP_3_BIN_PATH"
    exit 1
fi

APP_1_BIN_SIZE=$(wc -c < "$APP_1_BIN_PATH" | tr -d '[:space:]')
APP_2_BIN_SIZE=$(wc -c < "$APP_2_BIN_PATH" | tr -d '[:space:]')
APP_3_BIN_SIZE=$(wc -c < "$APP_3_BIN_PATH" | tr -d '[:space:]')

echo "APP_1_BIN_SIZE = ${APP_1_BIN_SIZE}"
echo "APP_2_BIN_SIZE = ${APP_2_BIN_SIZE}"
echo "APP_3_BIN_SIZE = ${APP_3_BIN_SIZE}"

CY_COMPONENTS_JSON_NAME="${BUILD_DIR}/components.json"
CY_OUTPUT_FILE_NAME_TAR="${BUILD_DIR}/ota-update.tar"

if [[ -z "$FLASH_AREA_IMG_1_SECONDARY_START" || -z "$FLASH_AREA_IMG_2_SECONDARY_START" || -z "$FLASH_AREA_IMG_3_SECONDARY_START" ]]; then
    echo "Error: Missing secondary slot offsets in flashmap.mk"
    echo "FLASH_AREA_IMG_1_SECONDARY_START=$FLASH_AREA_IMG_1_SECONDARY_START"
    echo "FLASH_AREA_IMG_2_SECONDARY_START=$FLASH_AREA_IMG_2_SECONDARY_START"
    echo "FLASH_AREA_IMG_3_SECONDARY_START=$FLASH_AREA_IMG_3_SECONDARY_START"
    exit 1
fi

echo "{\"numberOfComponents\":\"4\",\"version\":\"${APP_BUILD_VERSION}\",\"files\":["                    >  "$CY_COMPONENTS_JSON_NAME"
echo "{\"fileName\":\"components.json\"},"                             >> "$CY_COMPONENTS_JSON_NAME"
echo "{\"fileName\":\"${APP_1_NAME}.bin\",\"fileID\":\"1\",\"fileStartAdd\": \"$FLASH_AREA_IMG_1_SECONDARY_START\",\"fileSize\":\"$APP_1_BIN_SIZE\"}," >> "$CY_COMPONENTS_JSON_NAME"
echo "{\"fileName\":\"${APP_2_NAME}.bin\",\"fileID\":\"2\",\"fileStartAdd\": \"$FLASH_AREA_IMG_2_SECONDARY_START\",\"fileSize\":\"$APP_2_BIN_SIZE\"}," >> "$CY_COMPONENTS_JSON_NAME"
echo "{\"fileName\":\"${APP_3_NAME}.bin\",\"fileID\":\"3\",\"fileStartAdd\": \"$FLASH_AREA_IMG_3_SECONDARY_START\",\"fileSize\":\"$APP_3_BIN_SIZE\"}]}" >> "$CY_COMPONENTS_JSON_NAME"

echo "Create tarball"
echo "tar -cf $CY_OUTPUT_FILE_NAME_TAR components.json ${APP_1_NAME}.bin ${APP_2_NAME}.bin ${APP_3_NAME}.bin"
tar -cf "$CY_OUTPUT_FILE_NAME_TAR" -C "$BUILD_DIR" "components.json" "${APP_1_NAME}.bin" "${APP_2_NAME}.bin" "${APP_3_NAME}.bin"
if [[ ! $? = 0 ]]; then
    echo "postbuild error: tarball is not generated"
    exit 1
fi
