import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const read = path => readFileSync(path, 'utf8')
function rows(text, prefix) {
  return text.split(/\r?\n/).filter(line => line.startsWith('| ' + prefix))
    .map(line => line.split('|').slice(1, -1).map(cell => cell.trim()))
}

for (const [name, version, cases] of [
  ['rhythm-rules', 1, ['T4', 'T3', 'T3', 'T5']],
  ['harmony-runtime', 2, ['T1', 'T2', 'T6', 'T8']],
  ['library-results', 2, ['T5', 'T7', 'T7']]
]) {
  test(name + ' M0 traceability', () => {
    const id = 'PROD-' + name.toUpperCase()
    const dir = 'specs/product/' + name + '/'
    const spec = read(dir + 'spec.md')
    const header = spec.split(/^---\s*$/m)[1].split(/\r?\n/)
    for (const field of ['id: ' + id, 'requirements_version: ' + version,
      'spec_status: Reviewed', 'system_task: SYS-RHYTHM'])
      assert.ok(header.includes(field), field)
    assert.ok(read('SPEC.md').includes('(' + dir + 'spec.md)'))

    const requirements = rows(spec, id + '-REQ-')
    const criteria = rows(spec, id + '-AC-')
    const tasks = rows(read(dir + 'tasks.md'), id + '-TASK-')
    const tests = rows(read(dir + 'test-plan.md'), id + '-TEST-')
    const index = rows(read('TASKS.md'), id + '-TASK-')
    for (const table of [requirements, criteria, tasks, tests, index])
      assert.equal(table.length, cases.length)

    cases.forEach((level, i) => {
      const [req, ac, task, sample] = ['REQ', 'AC', 'TASK', 'TEST']
        .map(kind => id + '-' + kind + '-' + String(i + 1).padStart(3, '0'))
      const find = (table, key) => {
        const row = table.find(r => r[0] === key)
        assert.ok(row, key)
        return row
      }
      assert.ok(find(requirements, req)[1])
      assert.equal(find(criteria, ac)[1], req)
      const work = find(tasks, task)
      assert.equal(work[1], ac)
      assert.equal(work[5], sample)
      const plan = find(tests, sample)
      assert.deepEqual(plan.slice(1, 4), [req, ac, task])
      assert.equal(plan[4].split(' ')[0], level)
      assert.ok(plan[6] && plan[7], sample + ' input and expectation')
      const system = find(index, task)
      assert.deepEqual(system.slice(1, 6), [id, req, '[任务](' + dir + 'tasks.md)', 'SYS-RHYTHM', level])
    })
  })
}
