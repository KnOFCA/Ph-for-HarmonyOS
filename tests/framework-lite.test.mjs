import test from 'node:test'
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { existsSync, readFileSync } from 'node:fs'

const git = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trim()

test('framework tracks lite and matches the staged gitlink and sync baseline', () => {
  const head = git('-C', 'framework', 'rev-parse', 'HEAD')
  assert.equal(git('config', '-f', '.gitmodules', 'submodule.framework.branch'), 'lite')
  assert.equal(git('rev-parse', ':framework'), head)
  assert.equal(readFileSync('.framework-revision', 'utf8').trim(), head)
})

test('PFH contracts and evidence remain available without legacy governance', () => {
  for (const path of ['SPEC.md', 'DESIGN.md', 'TASKS.md', 'TEST_PLAN.md', 'VALIDATION.md',
    'evidence/README.md', 'specs/product/harmony-runtime/spec.md',
    'specs/product/library-results/spec.md', 'specs/product/rhythm-rules/spec.md'])
    assert.ok(existsSync(path), path)
  for (const path of ['tools/sdd', 'tools/validation', 'specs/_template', 'sdd.config.json'])
    assert.ok(!existsSync(path), path)
})

test('kernel matches the staged gitlink', () => {
  assert.equal(git('-C', 'kernel', 'rev-parse', 'HEAD'), git('rev-parse', ':kernel'))
})
