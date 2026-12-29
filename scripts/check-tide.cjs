// Estimate expansion of the rendered ridges on both sides of the channel.
// Linearized brightness constancy along rays from the horizon gives a
// fractional scale per frame. Normalize captures from both display scales.
const {execFileSync} = require('node:child_process')
const assert = require('node:assert/strict')
const width = 628
const size = width * width
const frames = execFileSync('ffmpeg', ['-v', 'error', '-framerate', '60', '-start_number', '1002',
  '-i', 'target/tide-frames/%04d.png', '-frames:v', '120', '-vf', 'scale=628:628',
  '-f', 'rawvideo', '-pix_fmt', 'gray', '-'], {maxBuffer: 128 * size})
assert.equal(frames.length, 120 * size)
function expansion(left, top, bottom) {
  const values = []
  for (let frame = 0; frame < 119; frame++) {
    let motion = 0, energy = 0
    for (let y = top; y < bottom; y++) {
      for (let x = left; x < left + 180; x++) {
        const i = size * frame + y * width + x, j = i + size
        const gx = frames[i+1] - frames[i-1] + frames[j+1] - frames[j-1]
        const gy = frames[i+width] - frames[i-width] + frames[j+width] - frames[j-width]
        const radial = (gx * (x - 314) + gy * (y - 350)) / 4
        motion -= radial * (frames[j] - frames[i])
        energy += radial * radial
      }
    }
    assert.ok(energy > 0, 'No landscape visible')
    values.push(motion / energy)
  }
  return values.sort((a,b) => a-b)
}
for (const left of [40,408]) {
  const far = expansion(left,375,414), near = expansion(left,470,540)
  console.log(left, 'median expansion per frame', {far:far[59], near:near[59]}, 'lower decile', near[11])
  assert.ok(near[11] > 0 && near[59] > far[59] && far[59] > 0, 'Expected forward parallax')
}
