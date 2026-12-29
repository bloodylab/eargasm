#!/usr/bin/env node
// Run from the repository root with a packaged executable. Capture and
// benchmark modes use an isolated library and never start playback.
const {execFileSync} = require('node:child_process')
const {writeFileSync, mkdirSync} = require('node:fs')
const {resolve} = require('node:path')
const executable = resolve(process.argv[2] || 'dist/Eargasm.app/Contents/MacOS/Eargasm')
mkdirSync('target', {recursive:true})

function quantile(samples, fraction) {
  const values = [...samples].sort((a,b) => a-b)
  return values[Math.ceil(values.length*fraction)-1] / 1000
}

for (const scene of ['home','scroll','catalog','halo']) {
  const args = scene === 'home' ? ['--frames'] : ['--frames','--'+scene]
  const runs = []
  for (let i=0; i<5; ++i) {
    const run = JSON.parse(execFileSync(executable,args,{encoding:'utf8',timeout:60000}))
    if (run.frames_us.length !== 240 || !run.frames_us.every(t => Number.isInteger(t) && t>0)) {
      throw new Error('Invalid frame intervals')
    }
    runs.push(run)
  }
  writeFileSync(`target/${scene}-frames.json`,JSON.stringify(runs)+'\n')
  const times = runs.flatMap(run => run.frames_us)
  const fps = times.length * 1e6 / times.reduce((a,b) => a+b,0)
  console.log(scene, {
    window_ms: quantile(runs.map(run => run.window_us),0.5),
    first_frame_ms: quantile(runs.map(run => run.home_us),0.5),
    fps, median_ms: quantile(times,0.5),
    p95_ms: quantile(times,0.95), p99_ms: quantile(times,0.99)
  })
}
