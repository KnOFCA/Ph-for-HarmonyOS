import { UIAbility } from '@kit.AbilityKit';
import { window } from '@kit.ArkUI';

import hrk from 'libentry.so';

export default class EntryAbility extends UIAbility {
  onBackground(): void {
    hrk.tablet(12);
  }

  onWindowStageDestroy(): void {
    hrk.tablet(5);
  }

  onWindowStageCreate(stage: window.WindowStage): void {
    try {
      stage.on('windowStageEvent', (event: window.WindowStageEventType) => {
        if (event === window.WindowStageEventType.ACTIVE) {
          hrk.tablet(19);
        }
        if (event === window.WindowStageEventType.INACTIVE || event === window.WindowStageEventType.HIDDEN) {
          hrk.tablet(event === window.WindowStageEventType.INACTIVE ? 11 : 12);
        }
      });
    } catch {
      console.error("PFH window listener unavailable");
    }
    stage.loadContent('pages/Index', (error) => {
      if (error.code) {
        console.error(`PFH page load failed: ${error.code}`);
      }
    });
  }
}
