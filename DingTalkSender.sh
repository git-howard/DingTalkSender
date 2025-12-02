#!/bin/bash

# Configuration
CONFIG_FILE="DingTalkSender.ini"
AUTHOR="https://github.com/git-howard/"

# 1. Check if config file exists, if not create template
if [ ! -f "$CONFIG_FILE" ]; then
    cat > "$CONFIG_FILE" <<EOF
[DingTalk]
; 钉钉机器人的Webhook地址
Webhook=https://oapi.dingtalk.com/robot/send?access_token=YOUR_ACCESS_TOKEN
; 消息中的关键字（如果使用了关键字安全设置）
Keyword=
EOF
    echo "[Info] Config file created at: $(pwd)/$CONFIG_FILE"
    echo "[Info] Please update the Webhook URL in $CONFIG_FILE before using."
    exit 1
fi

# 2. Check Arguments (Help Message)
if [ $# -lt 1 ]; then
    echo "Usage: $0 \"Your message here\""
    echo ""
    echo "Description:"
    echo "  Sends a message to a DingTalk robot using the configuration in $CONFIG_FILE."
    echo ""
    echo "Configuration:"
    echo "  The tool looks for '$CONFIG_FILE' in the same directory."
    echo "  If missing, a template will be created automatically."
    echo ""
    echo "Author:"
    echo "  $AUTHOR"
    exit 0
fi

# 3. Read Config
# Extract values using grep and cut (handling '=' in value)
# Also remove carriage returns (\r) in case the file was edited on Windows
WEBHOOK=$(grep "^Webhook=" "$CONFIG_FILE" | cut -d= -f2- | tr -d '\r')
KEYWORD=$(grep "^Keyword=" "$CONFIG_FILE" | cut -d= -f2- | tr -d '\r')

if [ -z "$WEBHOOK" ] || [[ "$WEBHOOK" == *"YOUR_ACCESS_TOKEN"* ]]; then
    echo "Error: Invalid Webhook in $CONFIG_FILE. Please configure it."
    exit 1
fi

# 4. Prepare Message
MESSAGE="$1"
if [ ! -z "$KEYWORD" ]; then
    # Use printf to handle newline correctly in variable
    FULL_MESSAGE="${KEYWORD}"$'\n'"${MESSAGE}"
else
    FULL_MESSAGE="$MESSAGE"
fi

# 5. JSON Escape and Construct Payload
# Try to use python3 for reliable escaping, fall back to sed/awk
if command -v python3 &> /dev/null; then
    # Python's json.dumps returns a quoted string with proper escaping
    ESCAPED_CONTENT=$(echo -n "$FULL_MESSAGE" | python3 -c 'import json,sys; print(json.dumps(sys.stdin.read()))')
    JSON_BODY="{\"msgtype\": \"text\", \"text\": {\"content\": $ESCAPED_CONTENT}}"
else
    # Basic shell escaping: backslash, double quote, newline
    # Note: This is a basic implementation and might not handle all edge cases like python does
    ESCAPED_CONTENT=$(echo "$FULL_MESSAGE" | sed 's/\\/\\\\/g' | sed 's/"/\\"/g' | awk '{printf "%s\\n", $0}' | sed 's/\\n$//')
    JSON_BODY="{\"msgtype\": \"text\", \"text\": {\"content\": \"$ESCAPED_CONTENT\"}}"
fi

# 6. Send Request
# Use curl to send POST request
# -s: Silent mode
# -H: Headers
# -d: Data
RESPONSE=$(curl -s -H "Content-Type: application/json" -d "$JSON_BODY" "$WEBHOOK")

# 7. Check Response
if [[ "$RESPONSE" == *"\"errcode\":0"* ]]; then
    echo "Message sent successfully."
else
    echo "Server Response: $RESPONSE"
    exit 1
fi
