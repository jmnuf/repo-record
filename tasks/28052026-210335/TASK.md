# Be able to add description at creation

## Metadata
STATUS: CLOSED
PRIORITY: 45
TAGS: [feature, QoL]

## Description
We should be able to have '-d' (shorthand for '--description') flag for the create command that takes an argument and writes that into the description section. It would be allowed to have multiple instances of it with each of these being a paragraph separate by 2 newlines.

So the following create usage:
```shell
$ rr create -p 50 "Fix weird bug" -d "Bug is weird, found by a user that was doing a peculiar workflow." -d "Not clear what we need to do to fix this. We have to investigate further in what is causing it but we got the reproduction steps:" -d "Repro steps..."
```

Would generate the following TASK.md file:
```md
# Be able to add description at creation

## Metadata
STATUS: OPEN
PRIORITY: 50
TAGS: []

## Description
Bug is weird, found by a user that was doing a peculiar workflow.

Not clear what we need to do to fix this. We have to investigate further in what is causing it but we got the reproduction steps:

Repro steps...
```

We could use a dynamic array as how we do for tags while reading the cli arguments.
