import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'

const name = process.argv[2]
const data = JSON.parse(readFileSync(process.argv[3] ?? '.sdd/m1-tablet/probes.json'))
const hap = readFileSync('src/entry/build/default/outputs/default/entry-default-signed.hap')
assert.equal(data.hap, createHash('sha256').update(hap).digest('hex').toUpperCase())
assert.equal(data.model, 'DAL-W20')
const log = data[name].join('\n')
const match = pattern => assert.match(log, pattern)
switch (name) {
  case 'stall':
  case 'overflow':
    match(name === 'stall' ? /freeze[\s\S]*ClockStall/ : /输入溢出.*pending=0/)
    match(/请重试.*audio=0 contacts=0[\s\S]*start base=0[\s\S]*progress/)
    assert.doesNotMatch(log, /end /)
    break
  case 'late':
    match(/late delta=1 pendingDelta=0 countDelta=0/)
    break
  case 'cross':
    match(/contacts=2 delayMs=/)
    match(/cross=2/)
    match(/up remaining=0/)
    break
  case 'cancel':
    match(/boundary cancelled=1 contacts=0/)
    match(/cancel before=1 after=0/)
    break
  case 'surface':
  case 'focus':
  case 'background':
  case 'route': {
    match({surface:/destroy[\s\S]*egl 3000 surface 1/,focus:/inactive/,background:/hidden/,route:/simulate route/}[name])
    const pause = log.match(/暂停 frame=(\d+) audio=0 contacts=0/)
    assert.ok(pause && Number(pause[1]) > 0)
    match(new RegExp('暂停 frame=' + pause[1] + '[\\s\\S]*resume frame=' + pause[1] + '[\\s\\S]*start base=' + pause[1] + '[\\s\\S]*progress'))
    assert.equal((log.match(/start base=/g) ?? []).length, 2)
    if (name === 'focus') assert.doesNotMatch(log, /hidden/)
    break
  }
  default: assert.fail(name)
}
console.log(name, 'PASS')
