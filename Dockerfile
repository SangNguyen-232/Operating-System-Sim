FROM alpine:3.23 AS build

RUN apk add --no-cache gcc make musl-dev
WORKDIR /build
COPY Makefile ./
COPY include/ include/
COPY src/ src/
COPY tests/check_mlq.c tests/
RUN make os && \
    gcc -iquote include -Wall tests/check_mlq.c obj/sched.o obj/queue.o -lpthread -o check_mlq && \
    ./check_mlq

FROM alpine:3.23

WORKDIR /app
COPY --from=build /build/os /build/check_mlq ./
COPY input/ input/

USER nobody
ENTRYPOINT ["./os"]
CMD ["demo"]
