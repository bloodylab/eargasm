#!/usr/bin/env node
// Test the packaged interface as a caller. Never touch an existing library.
const assert = require('node:assert/strict')
const {spawn, spawnSync} = require('node:child_process')
const fs = require('node:fs')
const os = require('node:os')
const path = require('node:path')
const {setTimeout: delay} = require('node:timers/promises')
const {once} = require('node:events')
const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'eargasm cli '))
const program = path.resolve(process.env.EARGASM_BIN || (process.platform === 'win32' ? 'target/eargasm.exe' : 'target/eargasm'))
const env = { ...process.env, EARGASM_HOME: profile }
for (const name of Object.keys(env)) {
  if (name.startsWith('EARGASM_') && name !== 'EARGASM_HOME') delete env[name]
}
function execute(args, timeout = 7000) {
  const result = spawnSync(program, args, {env, encoding:'utf8', timeout})
  assert.ifError(result.error)
  return result
}
function invoke(args, expected = 0) {
  const result = execute(args)
  assert.equal(result.status, expected, JSON.stringify({args,stderr:result.stderr}))
  if (expected) assert.ok(result.stderr.trim(), args.join(' '))
  return result.stdout
}
const json = (...args) => JSON.parse(invoke(args))

function checkReference(commands) {
  const file = 'docs/commands.md'
  const source = fs.readFileSync(file, 'utf8')
  let rows = '<!-- commands:start -->'
  let group
  for (const cmd of commands) {
    if (group !== cmd.group) {
      group = cmd.group
      rows += '\n\n### ' + group + '\n\n| Command | Behavior |\n|---|---|'
    }
    rows += '\n| `' + cmd.usage + '` | ' + cmd.summary + ' |'
  }
  rows += '\n\n<!-- commands:end -->'
  if (source.includes('\r\n')) rows = rows.replaceAll('\n', '\r\n')
  const updated = source.replace(/<!-- commands:start -->[\s\S]*?<!-- commands:end -->/, () => rows)
  assert.ok(updated.includes(rows))
  if (process.argv.includes('--write-reference')) fs.writeFileSync(file, updated)
  else assert.equal(source, updated, 'Refresh the index with node scripts/check-cli.cjs --write-reference')
}

function offline() {
  const commands = json('commands')
  checkReference(commands)
  assert.equal(new Set(commands.map(c => c.name)).size, commands.length)
  assert.deepEqual(commands, json('--commands'))
  const help = invoke(['--help'])
  for (const cmd of commands) assert.ok(help.includes(cmd.usage), cmd.name)
  for (const shell of ['bash','zsh','fish','powershell']) {
    const script = invoke(['completion',shell])
    for (const cmd of commands) assert.ok(script.includes(cmd.name))
  }
  assert.ok(invoke(['help','queue']).includes('queue-remove'))
  assert.ok(invoke(['play-search','--help']).includes('--kind'))
  const version = fs.readFileSync('package.blood','utf8').match(/version: "([^"]+)"/)[1]
  assert.equal(invoke(['version']).trim(), 'Eargasm ' + version)
  assert.deepEqual(fs.readdirSync(profile), [])
  assert.equal(json('status').status,'closed')
  assert.deepEqual(json('now-playing','--raw'),json('--status'))
  assert.equal(json('track','2').title,'Static Bloom')
  assert.equal(json('find','First','Light','--limit','1','--offset','1').items[0].id,2)
  assert.equal(json('stats').tracks,3)
  for (const name of ['library','history','liked','pinned','rated','unplayed','top','followed','blocked','queue-list','playlists']) {
    assert.deepEqual(json(name),json('--'+name))
  }
  for (const args of [['--typo'],['seek','--'],['find'],['page','invalid'],['volume','101'],['--next','--status'],
    ['queue-move','1'],['queue-jump','0'],['play-search','--kind','other','X'],['--playlist','1'],['--track','4'],
    ['timer','1441'],['--stop-at','24:00'],['--library','--limit','101'],['--help','does-not-match']]) invoke(args,2)
  invoke(['devices'],3)
  assert.equal(fs.existsSync(path.join(profile,'library.json')),false)
  console.log('CLI verified',commands.length,'commands, offline queries and errors')
}

// The window takes its lock before it opens the renderer and starts serving
// requests. Only the read-only startup probe may retry a missing reply.
async function waitForWindow(app) {
  const deadline = performance.now() + 10000
  for (;;) {
    assert.equal(app.exitCode,null,'Eargasm exited during startup')
    assert.equal(app.signalCode,null,'Eargasm was stopped during startup')
    const remaining = Math.ceil(deadline - performance.now())
    assert.ok(remaining > 0,'Eargasm did not answer status within 10 seconds')
    const result = execute(['status'],Math.min(7000,remaining))
    if (result.status === 0) {
      const state = JSON.parse(result.stdout)
      if (state.status !== 'closed') return state
    } else {
      assert.equal(result.status,3,result.stderr)
      assert.match(result.stderr,/^No reply from Eargasm\./)
    }
    await delay(100)
  }
}

async function live() {
  const app = spawn(program, ['volume','0'],{env,stdio:['ignore','ignore','inherit']})
  const done = once(app,'exit')
  try {
    const ready = await waitForWindow(app)
    assert.equal(ready.volume,0)
    assert.equal(json('devices').devices[0].id,1)
    assert.equal(json('output','1').volume,0)
    assert.equal(json('queue-list').total,3)
    assert.equal(json('queue-next','Afterimage').queue,4)
    assert.deepEqual(json('queue-list').items.map(t=>t.id),[1,3,2,3])
    json('queue-move','2','4')
    assert.deepEqual(json('queue-list').items.map(t=>t.id),[1,2,3,3])
    json('queue-remove','4')
    invoke(['queue-remove','1'],2)
    assert.equal(json('queue-clear').queue,1)
    assert.equal(json('queue-id','2').queue,2)
    assert.equal(json('like','on').liked,true)
    assert.equal(json('--like','on').liked,true)
    assert.equal(json('liked').total,1)
    json('pin','on')
    json('rate','5')
    assert.equal(json('pinned').items[0].stars,5)
    assert.equal(json('shuffle','on').shuffle,true)
    assert.equal(json('repeat','track').repeat,'one')
    assert.equal(json('mute','on').muted,true)
    assert.equal(json('volume-up','3').volume,3)
    assert.equal(json('volume-down').volume,0)
    for (const args of [['timer','1'],['timer','0'],['speed','75'],['search','Static','Bloom'],['page','settings'],['page','home']]) json(...args)
    assert.equal(json('now-playing').status,'stopped')
    assert.deepEqual(fs.readdirSync(path.join(profile,'control')),[])
    console.log('CLI verified live controls and IPC')
  } finally {
    app.kill()
    await done
  }
}
async function run() {
  try {
    offline()
    if (process.argv.includes('--live')) await live()
  } finally { fs.rmSync(profile,{recursive:true,force:true}) }
}
run().catch(error=>{console.error(error);process.exitCode=1})
