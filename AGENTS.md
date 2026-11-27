# From Program to System

## Purpose

This repository teaches how programs become running systems, progressing from execution through processes, memory, concurrency, networking, storage, and distributed systems. Its main purpose is to build a connected mental model through clear explanations and small, reproducible experiments.

The intended reader can already program and use basic data structures and the command line. Explain system mechanisms from first principles, then connect them to observable behavior. The learning path culminates in a distributed key-value store that combines the chapters into one incremental implementation.

## Learning Approach

- Organize each chapter around a core question and develop a continuous explanation across its lessons.
- Start with a small runnable experiment: ask the reader to predict, observe the result, inspect the evidence, and explain the mechanism.
- Distinguish general principles from language, compiler, ISA, ABI, operating-system, and toolchain details. Name the environment when behavior depends on it.
- Provide complete commands, prerequisites, expected behavior, and verification steps. Label optional tools and exercises clearly.
- Treat exact addresses, instruction sequences, timings, and sizes as environment-specific observations. Support performance claims with reproducible measurements.
- Keep the material self-contained. Integrate source material into the curriculum without referring to private documents, Google Docs, or the conversation that produced it. Cite public technical specifications and documentation where useful.

## Repository Organization

- `docs/` contains the chapter explanations and the VitePress learning site.
- `examples/` contains focused experiments grouped by chapter. Each chapter has one core example and at most two practice examples.
- `capstone/` contains the continuous KV-store project: in-memory operations, TCP access, WAL recovery, then replication and failure recovery within one group.
- `community/` contains reader notes and troubleshooting records.

Keep each capstone stage runnable and verifiable while preserving the behavior established in earlier stages. Favor understandable mechanisms and explicit failure models; sharding, cross-region replication, and multi-key transactions are outside the current scope.

## Markdown Formatting

- Write each prose paragraph on a single line. Do not hard-wrap text to a fixed column width.
- Keep blank lines between paragraphs and preserve Markdown structure, including separate headings, list items, and table rows.
- Keep each list item's prose on one line unless it contains multiple paragraphs or other block content.
- Preserve meaningful line breaks in code blocks, front matter, and other structured content.

## Verification

Run the relevant example checks when changing code or experiment instructions. Run `npm run docs:build` when changing the site content or navigation, and check local links. Report which checks ran and identify optional exercises that remain unverified.
