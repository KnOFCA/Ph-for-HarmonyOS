import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
const read = name => JSON.parse(readFileSync('.sdd/m2-tap/'+name+'.json','utf8'))
const hand = read('hand-150304'), replay = read('hand-replay'), controls = read('hand-controls')
assert.equal(hand.hap, read('device').hap)
assert.equal(hand.model,'DAL-W20')
assert.equal(Math.floor(1000000*(56*10+11*7)/(10*68)),936764)
assert.equal(hand.screen,'结算  手打  FAST  936764 分  最大连击 42  P 56  G 11  Miss 1  早 57  晚 0')
for (const [i,run] of [hand,replay].entries()) {
  const m = /19532 .*PFHM2: finish mode=(20|22) score=936764 p=56 g=11 miss=1 late=0 frame=(\d+)$/.exec(run.log)
  assert.ok(m && Number(m[2])>=1441920 && Number(m[1])===20+2*i)
}
assert.equal(replay.screen,hand.screen.replace('手打','回放')+'  逐音一致')
assert.equal(controls.replay,replay.screen)
assert.match(controls.retry,/^播放 +手打 +FAST +[0-3] \/ 30 s +连击 0$/)
assert.match(controls.home,/^就绪 +0 ms/)
if (process.argv[2] === 'controls') {
  console.log(controls.retry, controls.home)
  process.exit(0)
}
assert.equal(controls.direction,'先听到声音，色块随后到线')
// Reproduce the historical display defect. Never use queue late as hit timing.
assert.ok(controls.samples.some(line=>line.endsWith('P 12 ms')))
console.log('Original hand run reproduced. Late-hit total on old screen is unreliable.')
