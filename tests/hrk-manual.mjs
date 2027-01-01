import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'

const read = name => JSON.parse(readFileSync('.sdd/hrk-runtime/' + name + '.json', 'utf8'))
const run = read('manual')
const device = read('device')
const key = process.argv[2]
const item = run[key]
assert.equal(run.model, 'DAL-W20')
assert.equal(run.api, 26)
assert.equal(run.hap, device.hap)
assert.equal(run.hap, createHash('sha256').update(readFileSync('src/entry/build/default/outputs/default/entry-default-signed.hap')).digest('hex'))
assert.ok(item?.observation?.trim(), '缺用户观察')
function checkPlay(result, count, frames) {
  const match = /^finish mode=20 score=(\d+) p=(\d+) g=(\d+) miss=(\d+) late=(\d+) frame=(\d+)$/.exec(result.finish)
  assert.ok(match)
  const [, score, p, g, miss, rejected, frame] = match.map(Number)
  assert.equal(p + g + miss, count)
  assert.equal(score, Math.floor(1000000 * (10 * p + 7 * g) / (10 * count)))
  assert.equal(rejected, 0)
  assert.ok(frame >= frames + 1920)
  assert.ok(result.released)
  if (result.screen) {
    assert.ok(result.screen.includes(score + ' 分'))
    assert.ok(result.screen.includes('P ' + p + '  G ' + g + '  Miss ' + miss))
  }
}
switch (key) {
  case 'tap':
    checkPlay(item, 68, 1440000)
    assert.ok(item.overlappingReleases > 0)
    assert.equal(item.twoHands, true)
    break
  case 'hold':
    checkPlay(item, 90, 3744000)
    assert.equal(item.tracking, true)
    assert.equal(item.shapes, true)
    break
  case 'route':
  case 'normalRoute': {
    const mode = key === 'route' ? 'FAST' : 'NORMAL'
    const events = item.events.map(line => line.slice(13))
    const stop = events.findIndex(x => x.startsWith('output stop '))
    assert.ok(stop > 0)
    assert.ok(events.slice(0, stop).some(x => /^output bind type=(7|31) /.test(x)))
    assert.equal(events.slice(0, stop).filter(x => x.startsWith('mode ')).at(-1), 'mode ' + mode)
    assert.doesNotMatch(events.join('\n'), /simulate route|hidden|inactive/)
    const pause = /^暂停 frame=(\d+) audio=0 contacts=0 pending=0$/.exec(events[stop+1])
    assert.ok(pause)
    const frame = pause[1]
    assert.deepEqual(events.slice(stop+2, stop+8), [
      'resume frame=' + frame, '准备 frame=' + frame + ' audio=0 contacts=0 pending=0',
      events[stop+4], 'mode ' + mode, 'start base=' + frame, 'progress'
    ])
    assert.match(events[stop+4], /^output bind type=2 /)
    assert.ok(events.slice(stop+8).some(x => x.startsWith('end ' + mode + ' ')))
    const [ear, speaker] = item.outputSamples
    assert.match(ear, /device: NEARLINK$/)
    assert.match(speaker, /device: SPEAKER$/)
    assert.ok(ear.slice(0, 12) < speaker.slice(0, 12))
    assert.ok(item.events[0].slice(0, 12) <= ear.slice(0, 12))
    assert.ok(speaker.slice(0, 12) <= item.events[stop+2].slice(0, 12))
    assert.equal(item.confirmed, true)
    break
  }
  case 'preview': {
    const log = item.events.join('\n')
    assert.equal(item.output, 'SPEAKER')
    assert.equal(item.visualMs, 0)
    assert.match(log, /output bind type=2 [\s\S]*start base=0[\s\S]*progress[\s\S]*预览结束 frame=(\d+) audio=0 contacts=0 pending=0/)
    assert.ok(Number(log.match(/预览结束 frame=(\d+)/)[1]) >= 12 * 48000)
    break
  }
  case 'fourMotion': {
    const [hold, begin] = item.system
    assert.match(hold, /FourFingerTouchFSM --> four finger swipe hold\.$/)
    assert.match(begin, /FourFingerTouchFSM --> four finger swipe begin\.$/)
    const [four, cancel, inactive] = [3, 4, 8].map(i => item.events[i].slice(0, 12))
    assert.ok(four < hold.slice(0, 12) && hold.slice(0, 12) <= cancel &&
      cancel <= begin.slice(0, 12) && begin.slice(0, 12) < inactive)
    assert.deepEqual(item.events.slice(0, -1).map(x => x.slice(13).split(' delayMs')[0]), [
      'contacts=1', 'contacts=2', 'contacts=3', 'contacts=4',
      'cancel before=4 after=0', ...Array(3).fill('cancel before=0 after=0'), 'inactive'
    ])
    assert.match(item.events.at(-1).slice(13), /^暂停 frame=\d+ audio=0 contacts=0 pending=0$/)
    break
  }
  case 'four':
    assert.deepEqual(item.events.map(x => x.slice(13).split(' delayMs')[0]), [
      'contacts=1', 'contacts=2', 'contacts=3', 'contacts=4',
      'up remaining=3', 'up remaining=2', 'up remaining=1', 'up remaining=0'
    ])
    const times = item.events.map(x => Date.parse('2027-01-01T' + x.slice(0, 12) + 'Z'))
    assert.ok(times.every((time, i) => i === 0 || time >= times[i - 1]))
    assert.ok(times[4] - times[3] >= 1000)
    assert.equal(item.clear, true)
    break
  default: assert.fail('unknown check')
}
console.log(key, 'PASS')
