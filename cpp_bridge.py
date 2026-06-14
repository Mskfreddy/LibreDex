import subprocess
import json
import os
import sys

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

# Визначення виконуваного файлу ядра залежно від операційної системи (Windows або Linux/Mac)
if sys.platform == 'win32':
    CORE_EXE = os.path.join(BASE_DIR, 'libredex_core.exe')
else:
    CORE_EXE = os.path.join(BASE_DIR, 'libredex_core')

DATA_DIR = os.path.join(BASE_DIR, 'data')

def _call(module, action, params=None):
    """Базова функція для виклику C++ ядра."""
    if params is None:
        params = {}
        
    os.makedirs(DATA_DIR, exist_ok=True)
    
    cmd = [CORE_EXE, module, action]
    for k, v in params.items():
        cmd.append(f'{k}={v}')
        
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=5, cwd=BASE_DIR)
        
        if r.returncode != 0:
            print(f'[bridge] err ({module} {action}): {r.stderr}')
            return None
            
        out = r.stdout.strip()
        return json.loads(out) if out else None
        
    except subprocess.TimeoutExpired:
        print(f'[bridge] timeout: {module} {action}')
        return None
    except json.JSONDecodeError as e:
        print(f'[bridge] bad JSON ({module} {action}): {r.stdout!r}')
        return None
    except FileNotFoundError:
        print(f'[bridge] exe not found: {CORE_EXE}')
        return None

# ══ КОРИСТУВАЧІ ══════════════════════════════════
def get_user_by_email(email):
    return _call('user', 'get_by_email', {'email': email})

def get_user(uid):
    return _call('user', 'get_by_id', {'id': uid})

def create_user(nick, em, pw, role='user'):
    return _call('user', 'create', {
        'nickname': nick, 'email': em, 'password': pw, 'role': role
    })

def update_user(uid, nick, avatar=''):
    return _call('user', 'update', {
        'id': uid, 'nickname': nick, 'avatar': avatar or ''
    })

def get_all_users():
    return _call('user', 'get_all') or []

# ══ ГЛОБАЛЬНІ ІГРИ (адмін) ═══════════════════════
def add_game_global(title, year, genre, developer='', publisher='', platforms='', description='', cover_image=''):
    """Адмін додає нову гру до глобальної бази."""
    return _call('game', 'add_global', {
        'title': title, 'year': year, 'genre': genre,
        'developer': developer, 'publisher': publisher,
        'platforms': platforms, 'description': description,
        'cover_image': cover_image,
    })

def update_game_global(game_id, title, year, genre, developer='', publisher='', platforms='', description='', cover_image=''):
    """Адмін редагує існуючу гру в глобальній базі."""
    return _call('game', 'update_global', {
        'game_id': game_id, 'title': title, 'year': year, 'genre': genre,
        'developer': developer, 'publisher': publisher,
        'platforms': platforms, 'description': description,
        'cover_image': cover_image,
    })

def get_all_games_global():
    """Всі ігри глобальної бази (для вибору користувачем)."""
    return _call('game', 'get_global_all') or []

def delete_game_global(game_id):
    """Адмін повністю видаляє гру з глобальної бази."""
    return _call('game', 'delete_global', {'game_id': game_id})

def game_title_exists(title):
    """Перевірка унікальності назви (крім поточної при редагуванні)."""
    result = _call('game', 'check_title', {'title': title})
    return bool(result and result.get('exists'))

def get_game_detail(game_id):
    """Повна інформація про гру з глобальної бази."""
    return _call('game', 'get_detail', {'game_id': game_id})

# ══ КОЛЕКЦІЯ КОРИСТУВАЧА ═════════════════════════
def add_to_collection(user_id, game_id, status='planned'):
    """Користувач додає гру зі списку до своєї колекції."""
    return _call('game', 'add_to_collection', {
        'user_id': user_id, 'game_id': game_id, 'status': status, 'rating': 0
    })

def get_games(user_id, status='all', query='', sort='name'):
    """Колекція користувача з фільтром і сортуванням."""
    return _call('game', 'get_all', {
        'user_id': user_id, 'status': status, 'query': query, 'sort': sort
    }) or []

def get_game(ug_id, user_id):
    """Один запис колекції за id запису."""
    return _call('game', 'get_one', {'id': ug_id, 'user_id': user_id})

def get_game_by_gameid(game_id, user_id):
    """Знайти запис колекції за game_id (перевірка дублікату)."""
    return _call('game', 'get_by_gameid', {'game_id': game_id, 'user_id': user_id})

def update_game_status(ug_id, user_id, status):
    return _call('game', 'update_status', {
        'id': ug_id, 'user_id': user_id, 'status': status
    })

def update_game_rating(ug_id, user_id, rating):
    return _call('game', 'update_rating', {
        'id': ug_id, 'user_id': user_id, 'rating': rating
    })

def delete_game(ug_id, user_id):
    return _call('game', 'delete', {'id': ug_id, 'user_id': user_id})

def get_all_games_admin(status='all'):
    return _call('game', 'get_all_admin', {'status': status}) or []

def get_recent_cards(limit=10):
    return _call('game', 'get_recent', {'limit': limit}) or []

# ══ СТАТИСТИКА ════════════════════════════════════
def get_user_stats(user_id):
    return _call('stats', 'user_stats', {'user_id': user_id}) \
           or {'total': 0, 'planned': 0, 'in_progress': 0, 'completed': 0}

def get_admin_stats():
    return _call('stats', 'admin_stats') \
           or {'total_cards': 0, 'active_users': 0, 'completed': 0, 'in_progress': 0, 'total_records': 0}