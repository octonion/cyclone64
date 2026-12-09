# Current test status

Executed locally in the tool container with GCC 14.2.0, x86-64:

```
$ make check-map
./tests/test_sparse_map.sh
LP64 sparse page map smoke test: PASS
LP64 sparse page map smoke test: PASS
./tests/test_translation_map.sh
LP64 translation map smoke test: PASS
```

`make all` and `make check` remain **unexecuted** in this container
because GitHub's full upstream C source could not be cloned into it.
The API source anchors were independently checked against the pinned
public repository revision and each occurs exactly once.

Once on an internet-connected workstation, run `./bootstrap.sh` and
retain the full stdout/stderr including compiler and linker diagnostics.
