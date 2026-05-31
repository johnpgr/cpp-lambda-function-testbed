#!/usr/bin/env bash
set -euo pipefail

FUNCTION_NAME="freestanding-c"
REGION="sa-east-1"

echo "[1/4] Building..."
./build.sh

echo "[2/4] Packaging..."
zip -j lambda.zip bootstrap

echo "[3/4] Deploying..."
aws lambda update-function-code \
    --function-name "$FUNCTION_NAME" \
    --zip-file fileb://lambda.zip \
    --region "$REGION" \
    --output text --query 'CodeSize' \
    | xargs -I{} echo "      Uploaded {} bytes"

echo "[4/4] Waiting for update..."
aws lambda wait function-updated \
    --function-name "$FUNCTION_NAME" \
    --region "$REGION"

echo "Done. Invoking..."
aws lambda invoke \
    --function-name "$FUNCTION_NAME" \
    --payload '{}' \
    --cli-binary-format raw-in-base64-out \
    --log-type Tail \
    --query 'LogResult' \
    --output text \
    --region "$REGION" \
    /tmp/out.json | base64 -d | grep -E "Init Duration|Duration|Billed"
cat /tmp/out.json

echo ""
echo "[5/5] Ensuring Function URL and public permissions..."
# Check if function URL config exists, if not, create it
if ! aws lambda get-function-url-config --function-name "$FUNCTION_NAME" --region "$REGION" &>/dev/null; then
    echo "      Creating public Function URL..."
    aws lambda create-function-url-config \
        --function-name "$FUNCTION_NAME" \
        --auth-type NONE \
        --region "$REGION" >/dev/null
fi

# Ensure lambda:InvokeFunctionUrl is allowed publicly (NONE auth requires this)
aws lambda add-permission \
    --function-name "$FUNCTION_NAME" \
    --statement-id "FunctionURLAllowPublicAccess" \
    --action "lambda:InvokeFunctionUrl" \
    --principal "*" \
    --function-url-auth-type "NONE" \
    --region "$REGION" 2>/dev/null || true

# Ensure lambda:InvokeFunction is allowed publicly (needed for URL gateway to invoke function)
aws lambda add-permission \
    --function-name "$FUNCTION_NAME" \
    --statement-id "FunctionURLAllowPublicInvoke" \
    --action "lambda:InvokeFunction" \
    --principal "*" \
    --region "$REGION" 2>/dev/null || true

FUNCTION_URL=$(aws lambda get-function-url-config --function-name "$FUNCTION_NAME" --region "$REGION" --query "FunctionUrl" --output text)
echo "--------------------------------------------------------"
echo "Deployment successful! Active Lambda Function URL:"
echo "      $FUNCTION_URL"
echo "--------------------------------------------------------"

