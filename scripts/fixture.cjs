// Bind only on loopback. Keep the listener alive between the metadata
// response and the immediate request for the selected file.
const http = require("node:http");
const fs = require("node:fs");
const path = require("node:path");
const stream = require("./stream-fixture.cjs");
const root = process.env.EARGASM_HOME;
const replies = {
  jelly: { Items: [{ Id: "id", Name: "Title", AlbumArtist: "Band" }] },
  sub: { "subsonic-response": { status: "ok", searchResult3: { song: [{ id: "id", title: "Title" }] } } },
  cider: { data: { results: { "library-songs": { data: [{ id: "i.1", attributes: { name: "Test" } }] } } } }
};
const audio = fs.readFileSync("assets/0.mp3");
let ready = 0;
for (const [index, name] of Object.keys(replies).entries()) {
  const server = http.createServer((req, res) => {
    if (name === "jelly" && stream(req, res)) return;
    if (require("./episodes.cjs")(req,res)) return;
    const headers = req.rawHeaders.reduce((out, key, i, all) =>
      i % 2 ? out : out + key + ": " + all[i+1] + "\n", "");
    fs.appendFileSync(path.join(root, name + ".requests"), req.method + " " + req.url + "\n" + headers);
    let payload = "";
    req.on("data", chunk => { payload += chunk; });
    req.on("end", () => {
      if (req.url === "/api/v1/playback/refused") { res.writeHead(401); res.end(); return; }
      const {pathname, searchParams: params} = new URL(req.url, "http://localhost");
      const json = data => res.end(JSON.stringify(data));
      const sub = data => json({"subsonic-response": {status: "ok", ...data}});
      const post = req.method === "POST";
      if (name === "jelly" && req.headers["x-emby-token"] === "fixture") {
        if (pathname === "/Items" && params.get("SearchTerm") === "Catalog demo")
          return json({Items: [{Id:"catalog", Name:"Catalog demo", AlbumArtist:"Band"}]});
        if (pathname === "/Users/Me") return json({Id: "person"});
        if (params.get("IncludeItemTypes") === "Playlist" && params.get("UserId") === "person")
          return json({Items: [{Id: "mix", Name: "Mix"}]});
        if (pathname === "/Playlists/mix/Items" && params.get("UserId") === "person") {
          if (!post) return json(replies.jelly);
          res.writeHead(params.get("Ids") === "id,id" ? 204 : 400);
          return res.end();
        }
        if (pathname === "/Playlists" && post) {
          const data = JSON.parse(payload || "{}");
          if (data.Name === "List & Co" && data.UserId === "person" && data.IsPublic === false &&
              data.MediaType === "Audio" && data.Ids?.join(",") === "id,id") return json({Id: "created"});
          res.writeHead(403);
          return res.end();
        }
      }
      if (name === "sub" && params.get("apiKey") === "fixture") {
        if (pathname === "/rest/getPlaylists.view") return sub({playlists: {playlist: [{id:"mix", name:"Mix"}]}});
        if (pathname === "/rest/getPlaylist.view" && params.get("id") === "mix")
          return sub({playlist: {id:"mix", entry:[{id:"id", title:"Title"}]}});
        if (pathname === "/rest/createPlaylist.view" || pathname === "/rest/updatePlaylist.view") {
          const create = pathname.includes("create");
          const valid = create ? params.get("name") === "List & Co" : params.get("playlistId") === "mix";
          if (post && valid && params.getAll(create ? "songId" : "songIdToAdd").join(",") === "id,id")
            return sub({});
          return sub({status:"failed"});
        }
      }
      const song = req.url.startsWith("/Audio/") || req.url.startsWith("/rest/stream.view?");
      if (song && !pathname.startsWith("/Audio/catalog/") && fs.existsSync(path.join(root, "login"))) {
        res.writeHead(302, { "Location": "/login", "Content-Type": "text/html" });
        return res.end("<html>sign in</html>".repeat(100));
      }
      const body = song ? audio : Buffer.from(JSON.stringify(replies[name]));
      res.setHeader("Connection", "close");
      res.writeHead(200, { "Content-Type": song ? "audio/mpeg" : "application/json", "Content-Length": body.length });
      // Simulate a dropped transfer after enough bytes to pass the size check.
      if (song && !pathname.startsWith("/Audio/catalog/") && fs.existsSync(path.join(root, "partial"))) {
        res.end(body.subarray(0, 1024));
      } else res.end(body);
    });
  });
  server.listen(19882 + index, "127.0.0.1", () => {
    if (++ready === 3) fs.writeFileSync(path.join(root, "ready"), "");
  });
}
