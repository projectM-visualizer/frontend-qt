/**
 * projectM -- Milkdrop-esque visualisation SDK
 * Copyright (C)2003-2004 projectM Team
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 * See 'LICENSE.txt' included within this release
 *
 */

#ifndef QPIPEWIRE_AUDIO_THREAD
#define QPIPEWIRE_AUDIO_THREAD

#include <QObject>
#include <QTimer>
#include <QThread>
#include <QString>
#include <QMutex>
#include <QtDebug>

#include <atomic>

#include <pipewire/pipewire.h>
#include <pipewire/extensions/metadata.h>
#include <spa/param/audio/format-utils.h>

#include "qprojectm_mainwindow.hpp"
#include <QHash>
#include <QModelIndex>

class QPipeWireThread : public QThread
{
    Q_OBJECT

public:
    QPipeWireThread(int _argc, char **_argv, QProjectM_MainWindow * qprojectM_MainWindow);
    virtual ~QPipeWireThread();
    void run() override;

    QMutex * mutex();
    static void setAudioMutex(QMutex *mutex) { s_audioMutex = mutex; }
    void writeSettings();
    void readSettings();

    // Pause/resume audio delivery without tearing down the PipeWire stream.
    // Used by the unified backend to switch audio sources without re-initializing
    // PipeWire (which is unsafe within a single process).
    static void setAudioActive(bool active);

    // Device enumeration
    static const QHash<uint32_t, QString>& sourceList() { return s_sourceList; }
    static QString currentDeviceName() { return s_currentDeviceName; }
    static uint32_t currentNodeId() { return s_currentNodeId; }

public slots:
    void cleanup();
    void connectDevice(const QModelIndex& index);
    void connectDeviceById(uint32_t nodeId);

signals:
    void threadCleanedUp();
    void deviceChanged();

private:
    struct AudioData {
        pw_main_loop *loop;
        pw_stream *stream;
        QProjectM_MainWindow *mainWindow;
        QMutex *audioMutex;
        pw_core *core;
        pw_registry *registry;
        struct pw_proxy *metadata;
        struct spa_hook registry_listener;
        struct spa_hook stream_listener;
        struct spa_hook metadata_listener;
    };

    static void on_process(void *userdata);
    static void on_state_changed(void *data, enum pw_stream_state old_state,
                                  enum pw_stream_state state, const char *error);

    // Registry callbacks for device enumeration
    static void on_registry_global(void *data, uint32_t id,
                                   uint32_t permissions,
                                   const char *type,
                                   uint32_t version,
                                   const struct spa_dict *props);
    static void on_registry_global_remove(void *data, uint32_t id);
    static int on_metadata_property(void *data, uint32_t subject,
                                    const char *key, const char *type, const char *value);
    static uint32_t nodeIdForName(const QString &name);
    static void connectToDefaultSinkIfAuto();

    void enumerateDevices();
    void reconnect(uint32_t nodeId);

    // Thread-safe helper: schedule reconnect on PipeWire loop thread
    static int reconnect_callback(struct spa_loop *loop, bool async, uint32_t seq,
                                  const void *data, size_t size, void *user_data);

    int argc;
    char **argv;
    QProjectM_MainWindow *m_qprojectM_MainWindow;
    static QMutex *s_audioMutex;
    static AudioData s_data;
    static std::atomic<bool> s_audioActive;
    static QPipeWireThread *s_self;

    static struct pw_context *s_context;

    // Device storage
    static QHash<uint32_t, QString> s_sourceList;  // node_id -> display_name
    static QHash<uint32_t, QString> s_nodeNames;   // node_id -> pipewire node.name
    static QHash<uint32_t, bool> s_isSinkMap;      // node_id -> is_sink (true for monitors)
    static QString s_currentDeviceName;
    static QString s_defaultSinkName;
    static uint32_t s_currentNodeId;
};

#endif
