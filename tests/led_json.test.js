// Compiles the T-Dongle LED Web JSON helper for the host and checks that its error
// replies parse as JSON, including messages with quotes, backslashes and control
// characters, and replies cut short by a small buffer.
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import { mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import test from "node:test";
import { repoRoot } from "../scripts/validate.mjs";

const ledWeb = join(repoRoot, "projects", "t-dongle-led-web", "led_web");
const cc = process.env.CC || "cc";
const haveCc = spawnSync(cc, ["--version"]).status === 0;

test("led_error_json escapes the error text", { skip: !haveCc && `${cc} not found` }, () => {
  const dir = mkdtempSync(join(tmpdir(), "led-json-"));
  try {
    const exe = join(dir, "led_json_test");
    execFileSync(cc, [
      "-std=c11", "-Wall", "-Wextra", "-Werror",
      "-I", join(ledWeb, "include"),
      join(ledWeb, "led_json.c"), join(ledWeb, "test", "led_json_test.c"),
      "-o", exe,
    ]);
    const run = (size, ...messages) =>
      execFileSync(exe, [String(size), ...messages], { encoding: "utf8" }).trimEnd().split("\n");

    // The message led_settings_apply_json() returns for a bad "next" value.
    const messages = [
      'next must be "effect" or "color"',
      "brightness must be 0..100",
      "back\\slash",
      "tab\tnew\nline\u0001",
      "",
    ];
    const replies = run(160, ...messages);
    assert.equal(replies.length, messages.length);
    replies.forEach((line, i) => assert.deepEqual(JSON.parse(line), { ok: false, error: messages[i] }));
    assert.equal(replies[0], '{"ok":false,"error":"next must be \\"effect\\" or \\"color\\""}');

    // Too small for the whole message: cut before an escape, still valid JSON.
    for (const size of [24, 25, 30, 40, 41, 42]) {
      const [line] = run(size, messages[0]);
      assert.ok(line.length < size, `${size}: ${line}`);
      const reply = JSON.parse(line);
      assert.equal(reply.ok, false);
      assert.ok(messages[0].startsWith(reply.error), `${size}: ${line}`);
    }
    assert.deepEqual(run(23, "x"), ["ERROR"]);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});
