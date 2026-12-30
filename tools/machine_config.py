"""Read machine/machines.json: the machine targets with their name and PCB."""
import json

FIELDS = ('machine', 'friendly_name', 'pcb')


class MachineConfigError(Exception):
    pass


def load_machine_configs(path):
    """Return {machine: entry} in file order, or raise MachineConfigError."""
    try:
        with open(path, encoding='utf-8') as f:
            entries = json.load(f)
    except (OSError, ValueError) as exc:
        raise MachineConfigError(str(exc))
    if not isinstance(entries, list):
        raise MachineConfigError('expected a list of machine entries')
    configs = {}
    for entry in entries:
        if not isinstance(entry, dict) or not all(
                isinstance(entry.get(k), str) and entry[k] for k in FIELDS):
            raise MachineConfigError('entry %r needs %s' % (entry, ', '.join(FIELDS)))
        if entry['machine'] in configs:
            raise MachineConfigError('%s is listed twice' % entry['machine'])
        configs[entry['machine']] = entry
    return configs
