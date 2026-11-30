#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${IDF_PATH:?Activate ESP-IDF 5.5.3 first (uses its exact cJSON source)}"
test_dir="$(mktemp -d /tmp/passport-chat-tests.XXXXXX)"
trap 'rm -rf -- "$test_dir"' EXIT
json="$IDF_PATH/components/json/cJSON"
# Xcode deprecates sprintf in the upstream cJSON dependency; keep Werror on our code.
"${CC:-cc}" -std=c11 -Wno-deprecated-declarations -fsanitize=address,undefined \
  -I"$json" -c "$json/cJSON.c" -o "$test_dir/cjson.o"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -Imain -I"$json" tests/test_chat_core.c main/chat_core.c main/chat_response.c \
  "$test_dir/cjson.o" -o "$test_dir/chat-core"
"$test_dir/chat-core"

"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -Itests/chat_stubs -Imain tests/test_chat_store.c main/chat_core.c main/chat_store.c \
  -o "$test_dir/chat-store"
"$test_dir/chat-store"

mbed="$IDF_PATH/components/mbedtls/mbedtls"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -DMBEDTLS_CONFIG_FILE='"mbedtls_chat_config.h"' \
  -Itests/chat_stubs -Imain -I"$json" -I"$mbed/include" -I"$mbed/library" \
  tests/test_chat_upload.c main/chat_ark.c main/chat_core.c main/chat_response.c \
  "$mbed/library/base64.c" "$mbed/library/constant_time.c" "$test_dir/cjson.o" \
  -o "$test_dir/chat-upload"
"$test_dir/chat-upload"
