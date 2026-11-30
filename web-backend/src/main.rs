pub mod app_state;
pub mod config;
pub mod routes;

use crate::app_state::AppState;
use axum::Router;
use axum::extract::Request;
use axum::routing::{any, post};
use std::net::SocketAddr;
use std::sync::Arc;
use std::time::Duration;
use tokio::net::TcpListener;
use tokio::time::interval;
use tower_http::trace::TraceLayer;
use tracing_subscriber::fmt::format::PrettyFields;
use tracing_subscriber::layer::SubscriberExt;
use tracing_subscriber::util::SubscriberInitExt;
use tracing_subscriber::{Layer, filter};
use uuid::Uuid;

#[allow(clippy::unwrap_used)]
#[tokio::main]
async fn main() {
    let _ = dotenvy::dotenv();

    let file_appender = tracing_appender::rolling::daily("logs", "server.log");
    let (non_blocking_file, _guard) = tracing_appender::non_blocking(file_appender);
    tracing_subscriber::registry()
        .with(tracing_subscriber::fmt::layer().with_filter(filter::LevelFilter::DEBUG)) // Logs to stdout
        .with(
            tracing_subscriber::fmt::layer()
                .with_writer(non_blocking_file)
                .with_ansi(false)
                .fmt_fields(PrettyFields::new())
                .with_filter(filter::LevelFilter::INFO),
        ) // Logs to file
        .init();

    let shared_state = Arc::new(AppState::new());
    let timer_state = shared_state.clone();

    tokio::spawn(async move {
        let mut timer = interval(Duration::from_secs(5));
        loop {
            timer.tick().await;
            timer_state.mark_bot_offline_if_no_checkin().await;
        }
    });

    let app = Router::new()
        .route("/ws", any(routes::ws::handle))
        .route("/api/upload-image", post(routes::upload_image::handle))
        .route("/api/bot-poll", post(routes::bot_poll::handle))
        .with_state(shared_state)
        .layer(
            TraceLayer::new_for_http().make_span_with(|request: &Request| {
                let request_id = Uuid::new_v4().to_string();
                let request_method = request.method();
                let request_uri = request.uri();
                tracing::info!(
                    "Received request: {request_method} {request_uri} (id: {request_id})"
                );

                tracing::info_span!(
                    "request",
                    id = %request_id,
                    method = %request_method,
                    uri = %request_uri
                )
            }),
        );

    let listener = TcpListener::bind("127.0.0.1:3000").await.unwrap();
    axum::serve(
        listener,
        app.into_make_service_with_connect_info::<SocketAddr>(),
    )
    .await
    .unwrap();
}
