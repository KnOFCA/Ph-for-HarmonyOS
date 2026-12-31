import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const read = name => JSON.parse(readFileSync('.sdd/m3-song/' + name + '.json', 'utf8'))
const feedback = read('feedback')
const device = read('device')
assert.equal(feedback.hap, device.hap)
assert.equal(feedback.model, device.model)
assert.equal(feedback.prototype, '原型试玩可接受，功能无可见问题')
assert.deepEqual(feedback.deferred, ['谱面打磨', '点击反馈'])
for (const item of feedback.deferred) assert.ok(read('task').outOfScope.includes(item))
assert.equal(feedback.productAcceptance, 'Pending')
assert.equal(feedback.release, 'NotAccepted')
console.log(feedback.prototype, feedback.deferred)
