# syntax=docker/dockerfile:1.7
# Commit image for fallout2-ce: the engine's file loaders (MSG, INI, LIP, DAT2, ACM, PCX, FRM,
# string parsers) compiled as one sanitized static library, plus libFuzzer harnesses over them.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# SDL2 + zlib headers/libs from apt (upstream's vendored build FetchContent-clones them).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends libsdl2-dev zlib1g-dev curl ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# fpattern (upstream FetchContent's it at this exact commit, third_party/fpattern/CMakeLists.txt),
# pinned by commit + sha256 and built as a static, uninstrumented lib (SPEC §6.2 item 19).
ARG FPATTERN_COMMIT=8523173ec252c3b796fcdfca0fcc6329642fbbe3
ARG FPATTERN_SHA256=20718b12387482ca0f8fdb9da129b8c876dd9cd5086ba4ed1d45e5ef57c06bfc
RUN d=/opt/toolchains/deps/fpattern-1.9 && mkdir -p "$d/src" "$d/lib" "$d/include" \
 && curl -fsSL -o /tmp/fp.tgz https://github.com/alexbatalov/fpattern/archive/${FPATTERN_COMMIT}.tar.gz \
 && echo "${FPATTERN_SHA256}  /tmp/fp.tgz" | sha256sum -c - \
 && tar -xzf /tmp/fp.tgz --strip-components=1 -C "$d/src" \
 && cp -r "$d/src/include/fpattern" "$d/include/" \
 && mkdir -p /tmp/fpb && cd /tmp/fpb \
 && clang -O1 -g -gdwarf-3 -Dunix -I"$d/src/include" -c "$d/src/src/fpattern.c" -o fpattern.o \
 && ar rcs "$d/lib/libfpattern.a" fpattern.o \
 && cd / && rm -rf /tmp/fpb /tmp/fp.tgz && chmod -R a+rX "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
