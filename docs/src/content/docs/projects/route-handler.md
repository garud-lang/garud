---
title: "Project: Route handler"
description: Model a backend request router with shapes, tasks and branching, then run it over a list of requests.
---

Backend code is, at heart, a function from a request to a response. This project models that shape in plain Garud: a
`Request` goes in, a `Response` comes out, and a `route` task decides which one.

:::note
This project is a simulation. It builds requests in code and prints the responses, so it runs with the current beta
toolchain and needs no networking.
:::

## What you will use

[Shapes](/language/shapes/), [tasks](/language/tasks/), [`when` / `otherwise`](/language/control-flow/), string
concatenation, `as string`, and `each` over an array.

## The program

```garud title="router.grd"
shape Request {
    method: string,
    path: string,
}

shape Response {
    status: int,
    body: string,
}

task respond(status: int, body: string) gives Response {
    yield Response { status: status, body: body }
}

task route(req: Request) gives Response {
    when req.method != "GET" {
        yield respond(405, "method not allowed")
    }

    when req.path == "/" {
        yield respond(200, "welcome")
    } otherwise when req.path == "/health" {
        yield respond(200, "ok")
    } otherwise {
        yield respond(404, "not found")
    }
}

task main() {
    keep requests = [
        Request { method: "GET", path: "/" },
        Request { method: "GET", path: "/health" },
        Request { method: "POST", path: "/health" },
        Request { method: "GET", path: "/missing" },
    ]

    each req in requests {
        keep res = route(req)
        write(req.method + " " + req.path + " -> " + res.status as string + " " + res.body)
    }
}
```

## Run it

```sh
garud router.grd
```

```text
GET / -> 200 welcome
GET /health -> 200 ok
POST /health -> 405 method not allowed
GET /missing -> 404 not found
```

## How it works

1. **Two shapes** describe the data. A shape literal must set every field, so a `Response` can never be half built.
2. **`respond`** is a small constructor task. Putting construction in one place keeps `route` readable.
3. **`route`** rejects anything but `GET` first and returns early with `yield`. The `when / otherwise when /
   otherwise` chain then picks a response by path. Every path ends in a `yield`, which the checker requires
   ([E0403](/reference/error-codes/#e0403)).
4. **`main`** walks a list of requests with `each` and prints one line per response. `res.status as string` converts
   the integer so it can be joined to text.

## Try changing it

- Add a `"/users"` route that returns `200` and `"[]"`.
- Remove the final `otherwise` in `route` and run `garud --check router.grd` to see error
  [E0403](/reference/error-codes/#e0403).
- Change `status` to `"200"` in one `respond` call to see the type checker reject it with
  [E0301](/reference/error-codes/#e0301).
