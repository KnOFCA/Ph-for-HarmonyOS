import { UIAbility } from '@kit.AbilityKit';
import { window } from '@kit.ArkUI';

import hrk from 'libentry.so';

export default class EntryAbility extends UIAbility {
  onWindowStageCreate(stage: window.WindowStage): void {
    try {
      stage.on('windowStageEvent', (event: window.WindowStageEventType) => {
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
