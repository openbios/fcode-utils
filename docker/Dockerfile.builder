FROM debian:13

RUN apt-get -y update && \
    apt-get -y install build-essential git
