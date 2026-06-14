import os
import re
import uuid
import urllib.request
from functools import wraps
from flask import Flask, render_template, request, redirect, session, jsonify
from werkzeug.security import generate_password_hash, check_password_hash
from werkzeug.utils import secure_filename
import cpp_bridge as db

app = Flask(__name__)
app.secret_key = 'libredex_secret_key_2026'

UPLOAD_FOLDER = os.path.join('static', 'images', 'covers')
AVATAR_FOLDER = os.path.join('static', 'images', 'avatars')
ALLOWED_EXT   = {'png', 'jpg', 'jpeg', 'webp'}
app.config['UPLOAD_FOLDER'] = UPLOAD_FOLDER


# ══ SLUGIFY ════════════════════════════════════════

def slugify(text):
    text = str(text).lower()
    text = re.sub(r'[^a-z0-9а-яіїєґ]+', '-', text)
    return text.strip('-')

app.jinja_env.filters['slugify'] = slugify


# ══ ІНІЦІАЛІЗАЦІЯ ══════════════════════════════════

def ensure_admin():
    data_dir  = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'data')
    users_bin = os.path.join(data_dir, 'users.bin')
    if os.path.exists(users_bin) and os.path.getsize(users_bin) > 0:
        return
    os.makedirs(data_dir, exist_ok=True)
    pw_hash = generate_password_hash('admin1234')
    result  = db.create_user('Admin', 'admin@libredex.com', pw_hash, role='admin')
    if result and result.get('success'):
        print("\n" + "="*50)
        print("✅  Адміна створено автоматично!")
        print("    Email:  admin@libredex.com")
        print("    Пароль: admin1234")
        print("="*50 + "\n")

with app.app_context():
    os.makedirs(UPLOAD_FOLDER, exist_ok=True)
    os.makedirs(AVATAR_FOLDER, exist_ok=True)
    os.makedirs('data', exist_ok=True)
    ensure_admin()


# ══ ХЕЛПЕРИ ════════════════════════════════════════

def allowed_file(f):
    return '.' in f and f.rsplit('.', 1)[1].lower() in ALLOWED_EXT

def login_required(f):
    @wraps(f)
    def dec(*a, **kw):
        if 'user_id' not in session:
            return redirect('/login')
        return f(*a, **kw)
    return dec

def admin_required(f):
    @wraps(f)
    def dec(*a, **kw):
        if session.get('role') != 'admin':
            return redirect('/')
        return f(*a, **kw)
    return dec

def _any_admin_exists():
    users = db.get_all_users()
    return any(u.get('role') == 'admin' for u in users)

def _build_admin_stats():
    raw       = db.get_admin_stats()
    all_games = db.get_all_games_global()
    all_users = db.get_all_users()
    return {
        'total_cards':   len(all_games),
        'active_users':  len(all_users),
        'total_records': raw.get('total_records', 0),
        'completed':     raw.get('completed', 0),
        'in_progress':   raw.get('in_progress', 0),
    }

def download_cover(url, title):
    """Завантажує обкладинку з URL і зберігає локально. Повертає шлях."""
    try:
        os.makedirs(UPLOAD_FOLDER, exist_ok=True)
        ext   = url.split('?')[0].rsplit('.', 1)[-1].lower()
        if ext not in ALLOWED_EXT:
            ext = 'jpg'
        fname = f"game_{uuid.uuid4().hex[:8]}.{ext}"
        fpath = os.path.join(UPLOAD_FOLDER, fname)
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
        with urllib.request.urlopen(req, timeout=8) as resp:
            with open(fpath, 'wb') as f:
                f.write(resp.read())
        return f"images/covers/{fname}"
    except Exception as e:
        print(f"[cover] Не вдалося завантажити обкладинку: {e}")
        return ''


# ══ AUTH ════════════════════════════════════════════

@app.route('/register', methods=['GET', 'POST'])
def register():
    error        = None
    admin_exists = _any_admin_exists()
    if request.method == 'POST':
        nick     = request.form.get('nickname', '').strip()
        em       = request.form.get('email', '').strip()
        pw       = request.form.get('password', '').strip()
        is_admin = request.form.get('is_admin') == '1'
        if len(nick) < 3:
            error = 'Нікнейм занадто короткий (мінімум 3 символи)'
        elif '@' not in em:
            error = 'Введіть коректний e-mail'
        elif len(pw) < 6:
            error = 'Пароль занадто короткий (мінімум 6 символів)'
        else:
            if db.get_user_by_email(em):
                error = 'Цей e-mail вже зареєстрований'
            else:
                role = 'admin' if (is_admin and not admin_exists) else 'user'
                db.create_user(nick, em, generate_password_hash(pw), role=role)
                return redirect('/login')
    return render_template('register.html', error=error, no_admin=not admin_exists)


@app.route('/login', methods=['GET', 'POST'])
def login():
    error = None
    if request.method == 'POST':
        em   = request.form.get('email', '').strip()
        pw   = request.form.get('password', '').strip()
        user = db.get_user_by_email(em)
        if not user:
            error = 'Користувача з таким e-mail не знайдено'
        elif not check_password_hash(user['password_hash'], pw):
            error = 'Невірний пароль'
        else:
            session['user_id']  = user['id']
            session['nickname'] = user['nickname']
            session['role']     = user['role']
            session['avatar']   = user.get('avatar', '')
            return redirect('/')
    return render_template('login.html', error=error)


@app.route('/logout')
def logout():
    session.clear()
    return redirect('/login')


# ══ ГОЛОВНА СТОРІНКА ════════════════════════════════

@app.route('/')
@login_required
def index():
    status = request.args.get('status', 'all')
    query  = request.args.get('q', '')
    sort   = request.args.get('sort', 'name')
    games  = db.get_games(session['user_id'], status, query, sort)
    return render_template('index.html', games=games, total=len(games),
                           status=status, query=query, sort=sort)


# ══ КОЛЕКЦІЯ ════════════════════════════════════════

@app.route('/collection/add', methods=['GET', 'POST'])
@login_required
def collection_add():
    error = None
    if request.method == 'POST':
        game_id = request.form.get('game_id', '').strip()
        status  = request.form.get('status', 'planned')
        if not game_id:
            error = 'Оберіть гру зі списку'
        else:
            existing = db.get_game_by_gameid(int(game_id), session['user_id'])
            if existing:
                error = 'Ця гра вже є у вашій колекції'
            else:
                db.add_to_collection(session['user_id'], int(game_id), status)
                return redirect('/')

    search_query = request.args.get('q', '').lower().strip()
    genre_filter = request.args.get('genre', '').strip()
    sort_by      = request.args.get('sort', 'title')
    raw_games    = db.get_all_games_global()

    all_genres = set()
    for g in raw_games:
        for genre in str(g.get('genre', '')).split(','):
            g2 = genre.strip()
            if g2:
                all_genres.add(g2)
    available_genres = sorted(all_genres)

    if search_query:
        raw_games = [g for g in raw_games if search_query in str(g.get('title', '')).lower()]
    if genre_filter:
        raw_games = [g for g in raw_games if genre_filter.lower() in str(g.get('genre', '')).lower()]
    if sort_by == 'year_desc':
        raw_games.sort(key=lambda x: int(x.get('year', 0)), reverse=True)
    elif sort_by == 'year_asc':
        raw_games.sort(key=lambda x: int(x.get('year', 0)))
    else:
        raw_games.sort(key=lambda x: str(x.get('title', '')).lower())

    return render_template('collection_add.html',
                           all_games=raw_games,
                           available_genres=available_genres,
                           current_q=search_query,
                           current_genre=genre_filter,
                           current_sort=sort_by,
                           error=error)


@app.route('/game/status/<int:ug_id>', methods=['POST'])
@login_required
def update_status(ug_id):
    db.update_game_status(ug_id, session['user_id'], request.form.get('status'))
    return redirect(request.referrer or '/')


@app.route('/game/rating/<int:ug_id>', methods=['POST'])
@login_required
def update_rating(ug_id):
    db.update_game_rating(ug_id, session['user_id'],
                          int(request.form.get('rating', 0)))
    return redirect(request.referrer or '/')


@app.route('/game/delete/<int:ug_id>', methods=['POST'])
@login_required
def delete_game(ug_id):
    db.delete_game(ug_id, session['user_id'])
    if request.headers.get('X-Requested-With') == 'XMLHttpRequest':
        return jsonify({"success": True})
    return redirect('/')


@app.route('/game/<int:game_id>')
@login_required
def game_detail(game_id):
    game = db.get_game_detail(game_id)
    if not game:
        return redirect('/')
    entry = db.get_game_by_gameid(game_id, session['user_id'])
    if entry:
        game['status'] = entry.get('status', '')
        game['rating'] = entry.get('rating', 0)
        game['id']     = entry.get('id', None)
    else:
        game['status'] = ''
        game['rating'] = 0
        game['id']     = None
    game['game_id'] = game_id
    return render_template('game_detail.html', game=game)


# ══ ПРОФІЛЬ ═════════════════════════════════════════

@app.route('/profile')
@login_required
def profile():
    user  = db.get_user(session['user_id'])
    stats = db.get_user_stats(session['user_id'])
    return render_template('profile.html', user=user, stats=stats)


@app.route('/profile/edit', methods=['GET', 'POST'])
@login_required
def edit_profile():
    user  = db.get_user(session['user_id'])
    error = None
    if request.method == 'POST':
        nick   = request.form.get('nickname', '').strip()
        avatar = request.files.get('avatar')
        if len(nick) < 3:
            error = 'Нікнейм занадто короткий'
        else:
            avatar_path = user.get('avatar', '')
            if avatar and avatar.filename and allowed_file(avatar.filename):
                os.makedirs(AVATAR_FOLDER, exist_ok=True)
                fname = secure_filename(f"user_{session['user_id']}_{uuid.uuid4().hex[:6]}.jpg")
                avatar.save(os.path.join(AVATAR_FOLDER, fname))
                avatar_path = f"images/avatars/{fname}"
            db.update_user(session['user_id'], nick, avatar_path)
            session['nickname'] = nick
            session['avatar']   = avatar_path
            return redirect('/profile')
    return render_template('edit_profile.html', user=user, error=error)


# ══ АДМІН ═══════════════════════════════════════════

@app.route('/admin')
@login_required
@admin_required
def admin():
    stats        = _build_admin_stats()
    recent_cards = db.get_recent_cards(limit=10)
    return render_template('admin.html', stats=stats, recent_cards=recent_cards)


@app.route('/admin/users')
@login_required
@admin_required
def admin_users():
    return render_template('admin_users.html', users=db.get_all_users())


@app.route('/admin/games')
@login_required
@admin_required
def admin_games():
    games = db.get_all_games_global()
    return render_template('admin_games.html', games=games)


@app.route('/admin/add_game', methods=['GET', 'POST'])
@login_required
@admin_required
def admin_add_game():
    error = None
    if request.method == 'POST':
        title       = request.form.get('title', '').strip()
        year        = request.form.get('year', '').strip()
        genres      = request.form.getlist('genres')
        developer   = request.form.get('developer', '').strip()
        publisher   = request.form.get('publisher', '').strip()
        platforms   = request.form.get('platforms', '').strip()
        description = request.form.get('description', '').strip()
        cover_file  = request.files.get('cover')
        cover_url   = request.form.get('cover_url', '').strip()

        if not title:
            error = 'Введіть назву гри'
        elif not year.isdigit():
            error = 'Рік має бути числом'
        elif not genres:
            error = 'Оберіть хоча б один жанр'
        else:
            if db.game_title_exists(title):
                error = f'Гра "{title}" вже є в базі'
            else:
                genre_str  = ', '.join(genres)
                cover_path = ''

                # Пріоритет: завантажений файл > URL з RAWG
                if cover_file and cover_file.filename and allowed_file(cover_file.filename):
                    os.makedirs(UPLOAD_FOLDER, exist_ok=True)
                    safe  = secure_filename(cover_file.filename)
                    fname = f"game_{uuid.uuid4().hex[:8]}_{safe}"
                    cover_file.save(os.path.join(UPLOAD_FOLDER, fname))
                    cover_path = f"images/covers/{fname}"
                elif cover_url and cover_url.startswith('http'):
                    cover_path = download_cover(cover_url, title)

                db.add_game_global(
                    title=title, year=int(year), genre=genre_str,
                    developer=developer, publisher=publisher,
                    platforms=platforms, description=description,
                    cover_image=cover_path)
                return redirect('/admin/games')

    return render_template('admin_add_game.html', error=error)


@app.route('/admin/edit_game/<int:game_id>', methods=['GET', 'POST'])
@login_required
@admin_required
def admin_edit_game(game_id):
    game  = db.get_game_detail(game_id)
    error = None
    if not game:
        return redirect('/admin/games')

    if request.method == 'POST':
        title       = request.form.get('title', '').strip()
        year        = request.form.get('year', '').strip()
        genres      = request.form.getlist('genres')
        developer   = request.form.get('developer', '').strip()
        publisher   = request.form.get('publisher', '').strip()
        platforms   = request.form.get('platforms', '').strip()
        description = request.form.get('description', '').strip()
        cover_file  = request.files.get('cover')

        if not title:
            error = 'Введіть назву гри'
        elif not year.isdigit():
            error = 'Рік має бути числом'
        elif not genres:
            error = 'Оберіть хоча б один жанр'
        else:
            if title.lower() != game.get('title', '').lower() and db.game_title_exists(title):
                error = f'Гра "{title}" вже є в базі'
            else:
                genre_str  = ', '.join(genres)
                cover_path = game.get('cover_image', '')
                if cover_file and cover_file.filename and allowed_file(cover_file.filename):
                    if cover_path and not cover_path.startswith('http'):
                        old_full = os.path.join('static', cover_path)
                        if os.path.exists(old_full):
                            try:
                                os.remove(old_full)
                            except OSError as e:
                                print(f"[edit] Не вдалося видалити обкладинку: {e}")
                    os.makedirs(UPLOAD_FOLDER, exist_ok=True)
                    safe  = secure_filename(cover_file.filename)
                    fname = f"game_{uuid.uuid4().hex[:8]}_{safe}"
                    cover_file.save(os.path.join(UPLOAD_FOLDER, fname))
                    cover_path = f"images/covers/{fname}"
                db.update_game_global(
                    game_id=game_id, title=title, year=int(year),
                    genre=genre_str, developer=developer, publisher=publisher,
                    platforms=platforms, description=description,
                    cover_image=cover_path)
                return redirect('/admin/games')

    return render_template('admin_edit_game.html', game=game, error=error)


@app.route('/admin/game/delete/<int:game_id>', methods=['POST'])
@login_required
@admin_required
def admin_delete_game(game_id):
    game = db.get_game_detail(game_id)
    if game:
        cover_path = game.get('cover_image')
        db.delete_game_global(game_id)
        # Видаляємо локальний файл (не чіпаємо http-посилання)
        if cover_path and not cover_path.startswith('http'):
            full_path = os.path.join('static', cover_path)
            if os.path.exists(full_path):
                try:
                    os.remove(full_path)
                except Exception as e:
                    print(f"Помилка видалення обкладинки: {e}")
        return jsonify({"success": True})
    return jsonify({"success": False, "error": "Гру не знайдено"}), 404


if __name__ == '__main__':
    app.run(debug=True)