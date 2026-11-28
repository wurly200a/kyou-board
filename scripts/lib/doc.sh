#!/usr/bin/env bash
# 文書用コンテナ(pandoc + Typst + Noto CJK)でコマンドを実行するための共通関数。タスクから source して使う。
#
#   source "$REPO_ROOT/scripts/lib/doc.sh"
#   doc_image            # docker/doc/Dockerfile からイメージを作る(2 回目以降はキャッシュ)
#   in_doc <pandoc の引数...>
#
# ベースイメージの版は docker/doc/Dockerfile で固定する(ADR-0012)。

: "${DOC_IMAGE:=kyou-board/doc:local}"

doc_image() {
  docker build -q -t "$DOC_IMAGE" "$REPO_ROOT/docker/doc" >/dev/null
}

in_doc() { # 作業ディレクトリはリポジトリのルート(/work)。パスはルートからの相対で渡す
  docker run --rm \
    -v "$REPO_ROOT":/work -w /work \
    -u "$(id -u):$(id -g)" -e HOME=/tmp \
    "$DOC_IMAGE" "$@"
}

doc_fm() { # front matter の値を取得: doc_fm <file> <key>(scripts/tasks/check.sh の fm と同じ読み方)
  awk -v k="$2" 'NR==1&&$0!="---"{exit} NR>1&&$0=="---"{exit}
    NR>1{ split($0,a,":"); if(a[1]==k){ sub("^[^:]*:[ ]*",""); sub("[ ]*#.*$",""); print; exit } }' "$1"
}

doc_chapters() { # book.yaml の章を「file<TAB>generated」で順に出す
  awk '/^ *- file:/{ if(f!="") print f "\t" g; f=$3; g="false" }
       /^ *generated:/{ g=$2 }
       END{ if(f!="") print f "\t" g }' "$REPO_ROOT/docs/architecture/book.yaml"
}
