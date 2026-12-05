FROM gcc:14.3

ENV DEBIAN_FRONTEND=noninteractive


# Install required packages
RUN apt-get update --yes && apt-get install -y \
    wget build-essential libssl-dev zlib1g-dev libncurses5-dev libgdbm-dev libdb5.3-dev \
    libbz2-dev libexpat1-dev liblzma-dev libffi-dev libreadline6-dev libtinfo-dev \
    tcl-dev tk8.6-dev graphviz doxygen && \
    apt-get clean && rm -rf /var/lib/apt/lists/*

# Install Python 3.12
WORKDIR /tmp
RUN wget https://www.python.org/ftp/python/3.12.0/Python-3.12.0.tgz && \
    tar -xzf Python-3.12.0.tgz && \
    cd Python-3.12.0 && \
    ./configure --enable-optimizations && \
    make -j$(nproc) && \
    make altinstall && \
    ln -s /usr/local/bin/pip3.12 /usr/local/bin/pip && \
    cd .. && rm -rf Python-3.12.0*

# Install main Python packages
RUN pip install --upgrade pip setuptools wheel && \
    pip install cmake gcovr

# Copy documentation requirements.txt and install Python dependencies
WORKDIR /workspace
COPY ./doc/python/requirements.txt /tmp/requirements.txt
RUN pip install --upgrade pip setuptools wheel && \
    pip install -r /tmp/requirements.txt && \
    rm /tmp/requirements.txt

# Verify installations
RUN python3.12 --version && \
    python3.12 -m pip --version && \
    python3.12 -m venv --help