import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
const read = name => JSON.parse(readFileSync('.sdd/m3-song/' + name + '.json', 'utf8'))
const hand = read('hand')
assert.equal(hand.source, '用户本人在本轮对试玩项目的补充确认')
assert.equal(hand.model, 'DAL-W20')
assert.equal(hand.hap, read('device').hap)
assert.equal(hand.hap, read('feedback').hap)
assert.deepEqual(hand.finished, ['普通', '进阶'])
for (const action of ['形状辨识', '同押', '移动长按', '暂停', '重试', '返回']) {
  assert.equal(hand.observations[action], '正常', action)
}
console.log(hand.finished, hand.observations)
