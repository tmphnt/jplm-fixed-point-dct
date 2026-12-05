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

WORKDIR /app


COPY pyproject.toml uv.lock README.md ./

RUN uv sync --frozen --no-install-project

COPY . .

RUN uv sync --frozen

RUN mkdir -p /app/lfc_toolkit/temporary/vmaf_tool && \
    wget -O /app/lfc_toolkit/temporary/vmaf_tool/vmaf \
        https://github.com/Netflix/vmaf/releases/download/v2.2.1/vmaf && \
    chmod +x /app/lfc_toolkit/temporary/vmaf_tool/vmaf



ENTRYPOINT ["uv", "run", "lfc-toolkit", "--fulldocker"]