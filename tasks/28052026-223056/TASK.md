# Colorized CLI output

## Metadata
STATUS: OPEN
PRIORITY: 30
TAGS: [improvement]

## Description

Add color to CLI output for better scannability: green for OPEN, yellow for RESEARCHING, red for BLOCKED, grey for CLOSED. Highlight priority values and differentiate metadata from content in view output.

Use ANSI escape codes. Strip colors when output is piped (check isatty).
