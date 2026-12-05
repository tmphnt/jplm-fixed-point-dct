FROM gcc:14.3

RUN apt-get update && apt-get install -y \
    curl \
    git \
    cmake \
    ninja-build \
    ffmpeg \
    imagemagick \
    && rm -rf /var/lib/apt/lists/*

RUN curl -LsSf https://astral.sh/uv/0.10.7/install.sh | sh

ENV PATH="/root/.local/bin:$PATH"

# VMAF v2.2.1 (commit 9451ff4). Netflix only releases an x86-64 binary, so on other
# architectures (e.g. arm64 on Apple Silicon) it is built from source at the same tag.
# git is needed for the version string, and xxd for embedding the default VMAF model.
# -ffp-contract=off keeps floating-point rounding consistent with x86-64, and
# -Wno-error=incompatible-pointer-types is needed because GCC 14 turned that warning
# (present in the v2.2.1 sources) into an error.
ARG VMAF_VERSION=2.2.1
RUN mkdir -p /opt/vmaf && \
    if [ "$(uname -m)" = "x86_64" ]; then \
        wget -O /opt/vmaf/vmaf \
            https://github.com/Netflix/vmaf/releases/download/v${VMAF_VERSION}/vmaf ; \
    else \
        apt-get update && apt-get install -y meson xxd && rm -rf /var/lib/apt/lists/* && \
        git clone --depth 1 --branch v${VMAF_VERSION} https://github.com/Netflix/vmaf.git /tmp/vmaf && \
        CFLAGS="-ffp-contract=off -Wno-error=incompatible-pointer-types" \
        meson setup /tmp/vmaf/libvmaf/build /tmp/vmaf/libvmaf \
            --buildtype release \
            -Ddefault_library=static \
            -Denable_tests=false \
            -Denable_docs=false && \
        ninja -C /tmp/vmaf/libvmaf/build && \
        cp /tmp/vmaf/libvmaf/build/tools/vmaf /opt/vmaf/vmaf && \
        rm -rf /tmp/vmaf ; \
    fi && \
    chmod +x /opt/vmaf/vmaf

WORKDIR /app


COPY pyproject.toml uv.lock README.md ./

RUN uv sync --frozen --no-install-project

COPY . .

RUN uv sync --frozen

RUN mkdir -p /app/lfc_toolkit/temporary/vmaf_tool && \
    cp /opt/vmaf/vmaf /app/lfc_toolkit/temporary/vmaf_tool/vmaf



ENTRYPOINT ["uv", "run", "lfc-toolkit", "--fulldocker"]