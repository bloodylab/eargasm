// Real containers let the demuxer read an index and seek over HTTP. Encode
// only a few seconds of tone, then remux packets to build the long recording.
const { execFileSync } = require("node:child_process");
const fs = require("node:fs");
const http = require("node:http");
const path = require("node:path");
const { pipeline } = require("node:stream");

const root = process.env.EARGASM_HOME;
const seed = path.join(root, "tone.m4a");
const long = path.join(root, "long.m4a");
const short = path.join(root, "short.webm");
function generate(...args) {
  execFileSync("ffmpeg", ["-nostdin", "-v", "error", "-n", ...args], { timeout: 30000 });
}
generate("-f", "lavfi", "-i", "sine=frequency=330:sample_rate=16000:duration=10.24",
  "-c:a", "aac", "-b:a", "20k", seed);
generate("-stream_loop", "-1", "-i", seed, "-t", "29557", "-c:a", "copy",
  "-movflags", "+dash+global_sidx+skip_trailer", "-frag_duration", "10000000", "-f", "mp4", long);
generate("-f", "lavfi", "-i", "sine=frequency=440:sample_rate=48000:duration=6",
  "-c:a", "libopus", "-b:a", "48k", short);

function byteRange(header, size) {
  if (header === undefined) return [0, size - 1];
  const match = /^bytes=(\d*)-(\d*)$/i.exec(header);
  if (!match || (!match[1] && !match[2])) return null;
  const start = match[1] ? Number(match[1]) : Math.max(0, size - Number(match[2]));
  const end = match[1] && match[2] ? Math.min(Number(match[2]), size - 1) : size - 1;
  if (start > end) return null;
  return [start, end];
}

let expired = false;
function stream(req, res) {
  if (req.url === "/stream/stall") {
    req.resume();
    fs.writeFileSync(path.join(root, "stalled"), "");
    res.on("close", () => fs.writeFileSync(path.join(root, "cancelled"), ""));
    return true;
  }
  if (req.url === "/stream/expire" && req.headers.range !== "bytes=0-65535") expired = true;
  if (req.url === "/stream/rejected" || (req.url === "/stream/expire" && expired)) {
    req.resume();
    fs.appendFileSync(path.join(root, "refused"), req.url + "\n");
    res.writeHead(403).end();
    return true;
  }
  const name = req.url === "/stream/long" || req.url === "/stream/expire" ? "long" : req.url === "/stream/short" ? "short" : "";
  if (!name) return false;
  req.resume();
  if (req.method !== "GET" && req.method !== "HEAD") {
    res.writeHead(405, { Allow: "GET, HEAD" });
    res.end();
    return true;
  }
  const file = name === "long" ? long : short;
  const size = fs.statSync(file).size;
  const range = byteRange(req.headers.range, size);
  res.setHeader("Accept-Ranges", "bytes");
  if (!range) {
    res.writeHead(416, { "Content-Range": `bytes */${size}` });
    res.end();
    return true;
  }
  const [start, end] = range;
  res.setHeader("Content-Type", name === "long" ? "audio/mp4" : "audio/webm");
  res.setHeader("Content-Length", end - start + 1);
  if (req.headers.range) res.setHeader("Content-Range", `bytes ${start}-${end}/${size}`);
  res.writeHead(req.headers.range ? 206 : 200);
  if (req.method === "HEAD") res.end();
  else {
    fs.appendFileSync(path.join(root, "stream.requests"), `${name} ${start} ${end} ${size}\n`);
    // A seek can close the previous socket before its range is exhausted.
    pipeline(fs.createReadStream(file, { start, end }), res, () => {});
  }
  return true;
}

module.exports = stream;
if (require.main === module) {
  http.createServer((req, res) => {
    if (!stream(req, res)) res.writeHead(404).end();
  }).listen(19882, "127.0.0.1", () => fs.writeFileSync(path.join(root, "ready"), ""));
}
