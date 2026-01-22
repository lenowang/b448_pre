#!/bin/bash
NAMESPACE="${1:-codebase_b448_app}"
docker build -t "$NAMESPACE" .