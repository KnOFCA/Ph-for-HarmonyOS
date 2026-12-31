import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'

const read = path => JSON.parse(readFileSync('.sdd/m1-tablet/' + path + '.json', 'utf8'))
const run = read('route-fix/manual')
const hap = readFileSync('src/entry/build/default/outputs/default/entry-default-signed.hap')
assert.equal(run.hap, createHash('sha256').update(hap).digest('hex').toUpperCase())
assert.equal(run.model, 'DAL-W20')
const section = process.argv[2]
const item = run[section]
assert.ok(item.observation.trim())
const events = item.events.map(line => line.slice(13))
function resumed() {
  const i = events.findIndex(line => /^暂停 frame=[1-9]\d* audio=0 contacts=0 pending=0$/.test(line))
  assert.ok(i >= 0)
  const frame = events[i].match(/frame=(\d+)/)[1]
  assert.equal(events[i + 1], 'resume frame=' + frame)
  assert.match(events[i + 3], /^output bind type=2 /)
  assert.equal(events[i + 5], 'start base=' + frame)
  assert.equal(events[i + 6], 'progress')
}
switch (section) {
  case 'audio': {
    const sequence = item.pauseSequence.map(line => line.slice(13))
    let pauses = 0
    sequence.forEach((line, i) => {
      const pause = line.match(/^暂停 frame=(\d+) audio=0 contacts=0 /)
      if (!pause) return
      pauses++
      assert.equal(sequence[i + 1], "resume frame=" + pause[1])
      assert.equal(sequence[i + 2], "start base=" + pause[1])
    })
    assert.equal(pauses, 24)
    const ends = events.filter(e => e.startsWith('end '))
    assert.equal(ends.length, 20)
    ends.forEach((line, i) => {
      const m = line.match(/^end (FAST|NORMAL) round=(\d+) frame=(\d+) last=144000 count=2 late=0 flash=6$/)
      assert.ok(m, line)
      assert.equal(m[1], i < 10 ? 'FAST' : 'NORMAL')
      assert.equal(Number(m[2]), i % 10 + 1)
      assert.ok(Number(m[3]) >= 145920)
    })
    resumed()
    break
  }
  case 'touch': {
    const log = events.join('\n')
    assert.match(log, /cross=2[\s\S]*up remaining=0/)
    assert.match(log, /contacts=4 delayMs=\d+[\s\S]*up remaining=0/)
    assert.match(log, /boundary cancelled=1 contacts=0\nup remaining=0/)
    break
  }
  case 'route':
  case 'normalRoute': {
    const mode = section === 'route' ? 'FAST' : 'NORMAL'
    assert.equal(item.mode, mode)
    const stopped = events.findIndex(e => e.startsWith("output stop "))
    assert.ok(stopped > 0, "no route stop")
    // AudioPolicy reports NEARLINK while GAME preferred output can expose SCO (7).
    assert.ok(events.slice(0, stopped).some(e => /^output bind type=(7|31) /.test(e)))
    assert.equal(events.slice(0, stopped).filter(e => e.startsWith("mode ")).at(-1), "mode " + mode)
    assert.match(events[stopped + 1], /^暂停 frame=/)
    assert.equal(events[stopped + 5], "mode " + mode)
    assert.ok(events.some(e => e.startsWith('end ' + mode + ' ')))
    const [headset, speaker] = item.outputSamples.slice(-2)
    assert.match(headset, /device: NEARLINK$/)
    assert.match(speaker, /device: SPEAKER$/)
    const time = speaker.slice(0, 8)
    assert.ok(item.events[0].slice(0, 8) <= time && item.events.at(-1).slice(0, 8) >= time)
    assert.ok(events.some(e => e.startsWith('暂停 frame=')), mode + ' 耳机切至外放，前台未记录自动暂停')
    resumed()
    assert.doesNotMatch(events.join('\n'), /simulate route|hidden|inactive/)
    break
  }
  default: assert.fail(section)
}
assert.equal(item.result, 'PASS')
console.log(section, 'manual observation and PFHM1 events verified')
