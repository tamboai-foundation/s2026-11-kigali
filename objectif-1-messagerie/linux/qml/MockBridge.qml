pragma Singleton
import QtQuick
import models 1.0

// Pont UI <-> TModeler (compte + messagerie + publications).
//
// Ce singleton garde le nom et l'interface de l'ancien mock (les écrans QML n'ont pas changé),
// mais délègue maintenant aux vrais objets C++ adossés à TModeler (un par lot) :
//   A AccountBridge, B UsersBridge, C ConversationsBridge, D MessageBridge, E ReactionsBridge,
//   F1 PostsBridge, F2 MediaBridge, G1 LikesBridge, G2 CommentsBridge.
//
// Réactivité : chaque fonction lit d'abord la propriété "revision" (ou la liste) de l'objet concerné.
// Un binding QML qui appelle la fonction est ainsi réévalué dès que les données changent.
QtObject {
    id: bridge

    // --- Les objets C++ (l'utilisateur connecté leur est transmis via "me") ---
    property var account: AccountBridge {}
    property var usersB: UsersBridge { me: bridge.account.me }
    property var convB: ConversationsBridge { me: bridge.account.me }
    property var msgB: MessageBridge { me: bridge.account.me }
    property var reactB: ReactionsBridge { me: bridge.account.me }
    property var postsB: PostsBridge { me: bridge.account.me }
    property var likesB: LikesBridge { me: bridge.account.me }
    property var commentsB: CommentsBridge { me: bridge.account.me }
    property var mediaB: MediaBridge {}

    // --- Compte ---
    // { id, name, bio, identifier, joinedAt } ou null
    readonly property var user: account.user
    readonly property int me: account.me
    function restoreSession() { var r = account.restoreSession(); _bump(); return r }
    // login et register renvoient l'utilisateur, ou null en cas d'échec
    function login(identifier, password) { var r = account.login(identifier, password); _bump(); return r }
    function register(name, identifier, password) { var r = account.registerUser(name, identifier, password); _bump(); return r }
    function logout() { account.logout(); _bump() }
    function deleteAccount() { var r = account.deleteAccount(); _bump(); return r }

    // --- Messagerie ---
    // Les propriétés QVariantList du C++ sont relues à chaque accès à un élément : on passe par des fonctions
    // (copie unique) et on recalcule sur un compteur, incrémenté APRÈS la fin des enregistrements TModeler.
    property int _convTick: 0
    property var _convWatcher: Connections {
        target: bridge.convB
        function onConversationsChanged() { Qt.callLater(bridge._convTickLater) }
    }
    readonly property var conversations: {
        var tick = _convTick
        return convB.allConversations()
    }
    // Les réactions (lot E) sont jointes aux messages. Un changement de réaction ne recalcule PAS les messages
    // en direct : on attend la boucle d'événements (_tick), pour ne jamais relire la base à l'intérieur
    // du callback de changement de TModeler (risque de réentrance).
    property int _tick: 0
    // Après une action explicite (enregistrement TModeler terminé), on peut recalculer tout de suite :
    // une lecture juste après login / send / createConversation voit donc des données à jour.
    function _bump() { _tick++; _convTick++ }
    // Fonctions nommées : Qt.callLater fusionne les appels répétés à la même fonction (une seule mise à jour par tour
    // de boucle d'événements, même après de nombreux envois d'affilée).
    function _tickLater() { _tick++ }
    function _convTickLater() { _convTick++ }
    property var _reactionsWatcher: Connections {
        target: bridge.reactB
        function onReactionsChanged() { Qt.callLater(bridge._tickLater) }
    }
    property var _msgWatcher: Connections {
        target: bridge.msgB
        function onMessagesChanged() { Qt.callLater(bridge._tickLater) }
    }
    function _withReactions(list) {
        var all = reactB.reactionsForAll()   // une seule lecture de la table des réactions
        var out = []
        for (var i = 0; i < list.length; i++) {
            var n = Object.assign({}, list[i])
            n.reactions = all[String(list[i].id)] || {}
            out.push(n)
        }
        return out
    }
    // Calculé à la demande (toujours à jour), et réévalué dans un binding à chaque changement de message ou de réaction
    function messagesOf(conversationId) {
        var tick = _tick
        return _withReactions(msgB.messagesOf(conversationId))
    }
    function lastMessage(conversationId) {
        var tick = _tick
        var last = msgB.lastMessage(conversationId)
        return (last === undefined || last === null) ? null : last
    }
    function send(conversationId, text, replyToId) { msgB.send(conversationId, text, replyToId || 0); _tick++ }
    function edit(id, text) { var r = msgB.edit(id, text); _tick++; return r }
    function remove(id) { var r = msgB.remove(id); _tick++; return r }
    function react(id, emoji) { var r = reactB.react(id, emoji); _tick++; return r }
    function markRead(id) { convB.markRead(id); _bump() }
    function setPinned(id, v) { convB.setPinned(id, v); _bump() }
    function setMuted(id, v) { convB.setMuted(id, v); _bump() }
    function setArchived(id, v) { convB.setArchived(id, v); _bump() }
    function createConversation(title) { var r = convB.createConversation(title); _bump(); return r }

    // --- Utilisateurs ---
    // Tous les utilisateurs (moi en premier), filtrés par la recherche (nom ou description)
    function users(query) {
        var rev = usersB.revision
        var list = usersB.users(query || "")
        var mine = bridge.account.me
        return list.filter(function (u) { return u.id === mine })
                   .concat(list.filter(function (u) { return u.id !== mine }))
    }
    function userById(id) {
        var rev = usersB.revision
        var u = usersB.userById(id)
        if (!u || u.id === undefined)
            return null
        // La date d'inscription n'est connue que du compte connecté (lot A)
        var mineAccount = bridge.account.user
        if (mineAccount && mineAccount.id === u.id)
            u = Object.assign({}, u, { joinedAt: mineAccount.joinedAt })
        return u
    }
    function timeAgo(t) { return usersB.timeAgo(t) }
    function authorName(id) {
        var rev = usersB.revision
        return usersB.authorName(id)
    }
    function updateProfile(name, bio) { return usersB.updateProfile(name, bio) }

    // --- Publications (photo ou vidéo) ---
    readonly property var posts: {
        var rev = postsB.revision
        return postsB.feed()
    }
    function feed() {
        var rev = postsB.revision
        return postsB.feed()
    }
    function userPosts(userId) {
        var rev = postsB.revision
        return postsB.userPosts(userId)
    }
    function publish(caption, mediaPath) { return postsB.publish(caption, mediaPath || "") }
    function editPost(id, caption) { return postsB.editPost(id, caption) }
    function removePost(id) { return postsB.removePost(id) }
    // Aime ou n'aime plus (bascule) pour l'utilisateur connecté
    function toggleLike(id) { return likesB.toggleLike(id) }

    // --- Commentaires ---
    function commentsOf(postId) {
        var rev = commentsB.revision
        return commentsB.commentsOf(postId)
    }
    function commentCount(postId) {
        var rev = commentsB.revision
        return commentsB.commentCount(postId)
    }
    function addComment(postId, text, parentId) { return commentsB.addComment(postId, text, parentId || 0) }
    function editComment(id, text) { return commentsB.editComment(id, text) }
    function removeComment(id) { return commentsB.removeComment(id) }
    function toggleCommentLike(id) { return commentsB.toggleCommentLike(id) }
}
