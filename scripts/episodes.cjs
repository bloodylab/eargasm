// One second of silent mono PCM, generated entirely in memory.
const wav = Buffer.alloc(16044)
wav.write('RIFF')
wav.writeUInt32LE(wav.length - 8, 4)
wav.write('WAVEfmt ', 8)
wav.writeUInt32LE(16, 16)
wav.writeUInt16LE(1, 20)
wav.writeUInt16LE(1, 22)
wav.writeUInt32LE(8000, 24)
wav.writeUInt32LE(16000, 28)
wav.writeUInt16LE(2, 32)
wav.writeUInt16LE(16, 34)
wav.write('data', 36)
wav.writeUInt32LE(wav.length - 44, 40)

module.exports = (req, res) => {
  if (!req.url.startsWith('/episode/')) return false
  req.resume()
  if (req.url === '/episode/unsafe' || req.url === '/episode/redirect') {
    res.writeHead(302, {Location: req.url === '/episode/unsafe' ? 'file:///bad' : '/episode/audio'})
    res.end()
  } else if (req.url === '/episode/bad') {
    res.writeHead(200, {'Content-Type': 'text/html'})
    res.end('<html>' + 'x'.repeat(1024) + '</html>')
  } else {
    res.writeHead(200, {'Content-Type': 'audio/wav', 'Content-Length': wav.length, Connection: 'close'})
    res.end(req.url === '/episode/partial' ? wav.subarray(0, 1024) : wav)
  }
  return true
}
