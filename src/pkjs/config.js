module.exports = [
  {
    type: 'heading',
    defaultValue: 'Radar'
  },
  {
    type: 'text',
    defaultValue: 'Hour and minute sectors fill the disc from 12 o\'clock in solid shades of the primary color. The sector from 12 to the minute hand is darker when the minute hand leads and lighter when it follows. The area between the hour and minute hands is always the primary color. Hour and minute hands use the primary color; the seconds hand is a lighter shade of it. Digital time sits on top when enabled.'
  },
  {
    type: 'section',
    items: [
      {
        type: 'heading',
        defaultValue: 'Colors'
      },
      {
        type: 'color',
        messageKey: 'BackgroundColor',
        defaultValue: '0x000000',
        label: 'Background',
        sunlight: true
      },
      {
        type: 'color',
        messageKey: 'HoursColor',
        defaultValue: '0x55AAFF',
        label: 'Primary color',
        sunlight: true
      },
      {
        type: 'toggle',
        messageKey: 'ShowDigitalTime',
        label: 'Show digital time',
        defaultValue: true
      },
      {
        type: 'color',
        messageKey: 'TimeColor',
        defaultValue: '0xFFFFFF',
        label: 'Digital time',
        sunlight: true
      }
    ]
  },
  {
    type: 'section',
    items: [
      {
        type: 'heading',
        defaultValue: 'Seconds'
      },
      {
        type: 'select',
        messageKey: 'SecondsInterval',
        defaultValue: '10',
        label: 'Update every',
        options: [
          { label: '1 second', value: '1' },
          { label: '10 seconds', value: '10' },
          { label: '30 seconds', value: '30' },
          { label: 'Balanced', value: 'adaptive' }
        ]
      },
      {
        type: 'text',
        defaultValue: 'Finer updates use more battery while the watch is awake. Balanced uses a 1-second sweep while the backlight is on, and for ten seconds after a wrist flick, then drops to every ten seconds. When it drops, the seconds hand stays put until the next 10-second mark instead of jumping back. Sleep when idle also helps if you want a 1-second sweep while worn.'
      }
    ]
  },
  {
    type: 'section',
    items: [
      {
        type: 'heading',
        defaultValue: 'Battery'
      },
      {
        type: 'toggle',
        messageKey: 'BatterySave',
        label: 'Sleep when idle',
        defaultValue: false
      },
      {
        type: 'text',
        defaultValue: 'Stops all Radar updates while charging, or after about five minutes with no motion. The screen goes black so a frozen time is not mistaken for the current time. Unplugging wakes the face. Shake or tap the watch to wake from idle sleep. Off-wrist is inferred from stillness, not a worn sensor.'
      }
    ]
  },
  {
    type: 'submit',
    defaultValue: 'Save'
  }
];
